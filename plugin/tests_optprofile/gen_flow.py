# Writes fx/LRA-OptFlow-<market>-<series>-20261221.csv from the seven real stream fixtures with the LRA OptStream reader's own code
# (optstream_reader.py 1.3.0, flow_step / flush_minute) at the snapshot's own time (the minute after its W line, so the IV's time to
# expiry is real): second 0-1 the board as it was (the baseline), second 2 three trades - a put
# below the futures 7 at the bid the second before, a near-money call 4 at the ask, another put 2 between the bid and the ask - then the
# board unchanged for 2 minutes more (two minutes flushed). t_ofl.cpp reads these files with OptFlowLogic: the writer and the reader agree.
# python3 gen_flow.py <dir of optstream_reader.py>
import datetime, glob, os, sys
sys.path.insert(0, sys.argv[1] if len(sys.argv) > 1 else '.')
import optstream_reader as R
here = os.path.dirname(os.path.abspath(__file__))
for p in sorted(glob.glob(os.path.join(here, 'fx', 'LRA-OptStream-*.csv'))):
    fname = os.path.basename(p)
    txt = open(p, newline='').read()
    a = R.parse_board(txt)
    w = [l for l in txt.split('\r\n') if l.startswith('W,')][0].split(',')[1]
    T0 = datetime.datetime.strptime(w, '%Y-%m-%d %H:%M:%S').replace(second=0) + datetime.timedelta(minutes=1)   # the minute after the snapshot
    u = a['u']; fm = (float(u[4]) + float(u[5])) / 2
    ks = sorted(a['rows'], key=float)
    ok = lambda x: R.num(x)[0] and R.num(x)[1] > 0
    pi = ui = ci = None
    for k in reversed(ks):
        f = a['rows'][k]
        if float(k) <= fm and ok(f[12]) and R.num(f[13])[0]:
            if pi is None: pi = k
            elif ui is None: ui = k; break
    for k in ks:
        f = a['rows'][k]
        if float(k) >= fm and ok(f[5]): ci = k; break
    b = {'u': list(u), 'rows': {k: list(v) for k, v in a['rows'].items()}}
    def bump(k, vi, li, n, px):
        f = b['rows'][k]; ok_, v = R.num(f[vi]); f[vi] = R.fmt((v if ok_ else 0) + n); f[li] = R.fmt(px)
    bump(pi, 16, 15, 7, R.num(a['rows'][pi][12])[1])                                       # at the bid
    bump(ci, 8, 7, 4, R.num(a['rows'][ci][5])[1])                                          # at the ask
    f = a['rows'][ui]; bump(ui, 16, 15, 2, 0.5 * (R.num(f[12])[1] + R.num(f[13])[1]))      # between
    fl = R.BoardFlow(R.session_date(T0), fname)
    lines = []
    for s in range(0, 126):
        lines += R.flow_step(fl, a if s < 2 else b, T0 + datetime.timedelta(seconds=s))
    out = os.path.join(here, 'fx', R.flow_name(fname, R.session_date(T0)))
    with open(out, 'w', newline='') as f:
        f.write(R.FLOW_HEAD % (R.session_date(T0).isoformat(), fname[len('LRA-OptStream-'):-4]) + ''.join(x + '\r\n' for x in lines))
    print(os.path.basename(out), 'T', sum(x.startswith('T,') for x in lines), 'F', sum(x.startswith('F,') for x in lines),
          'M', sum(x.startswith('M,') for x in lines), 'put', pi, 'call', ci, 'between', ui)
