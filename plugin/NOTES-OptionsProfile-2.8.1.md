# lsOptionsProfile 2.8.1 (2026-12-22, 23:15 CT)
Asked: Rassul 22:43 CT "can you do a design, code and independent reiview, memory leaks etc.. make sure everything we covered is bug /error free and doesn't have memory leaks".
Changed after the independent review: loadFile reads the file before it lets go of the old data; oll::fresh is false after 3:00 PM; a symbol outside the 7 markets clears the chart; a new
label clears the old LRA_OPC_ key; the normal day's range is measured again once 200 more candles are loaded; LRA-OptReadMQ-*.csv has the chart's label as its last column.
With it: lsLimitProfile 2.99.2 (same contract rule in both).
Tests: t_oll 80, t_opf_mq 29 (night + market-hours clock), t_opf_host 33, t_opf240 35, t_olp 111; soak 20,000 updates: memory flat.
Not verified: his IRT (needs a start of IRT; it installs while IRT is closed).
