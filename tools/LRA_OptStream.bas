Attribute VB_Name = "LRA_OptStream"
' LRA OptStream v1.1.0 (2026-12-20)
' Rassul 20:57 "i shouldnt have to create files everytime".
' 1.1.0 (21:20 "rithmic allows you to open saved spreadsheed as well as name the
' stream"): any sheet whose name ends in "Full" and whose A1 is "Underlying
' Symbol" is a board (Set Stream Name renames it, Linkable Mode puts several
' boards in one workbook); every such sheet in every open workbook is read.
' Excel add-in: every second, for every R|Trader Pro Options Board stream
' (Create Live Streaming Spreadsheet), write the strikes around the money to
'   %USERPROFILE%\InvestorRT\rtx\lsFlexLevels\LRA-OptStream-<product>-<series>.csv
' plus LRA-OptStream-status.txt. READ ONLY: it never writes to any workbook and
' never touches the order sheets.
Option Explicit

Private Const OS_VERSION As String = "1.1.0"
Private Const OS_HALF As Long = 60          ' strikes kept on each side of the money
Private mNext As Date
Private mOn As Boolean

Public Sub Auto_Open()
    OsStart
End Sub

Public Sub Auto_Close()
    OsStop
End Sub

Public Sub OsStart()
    If mOn Then Exit Sub
    mOn = True
    OsSchedule
End Sub

Public Sub OsStop()
    On Error Resume Next
    If mOn Then Application.OnTime EarliestTime:=mNext, Procedure:=OsProc(), Schedule:=False
    mOn = False
End Sub

Private Function OsProc() As String
    OsProc = "'" & ThisWorkbook.Name & "'!OsTick"
End Function

Private Sub OsSchedule()
    On Error Resume Next
    mNext = Now + TimeSerial(0, 0, 1)
    Application.OnTime EarliestTime:=mNext, Procedure:=OsProc()
End Sub

Public Sub OsTick()
    On Error Resume Next
    If Not mOn Then Exit Sub
    OsWriteAll
    OsSchedule
End Sub

Public Sub OsWriteAll()
    OsWriteAllTo Environ$("USERPROFILE") & "\InvestorRT\rtx\lsFlexLevels\"
End Sub

Public Sub OsWriteAllTo(ByVal d As String)
    Dim wb As Workbook, ws As Worksheet, n As Long, st As String, res As String
    Dim iw As Long, isht As Long, isb As Boolean
    On Error Resume Next
    For iw = 1 To Application.Workbooks.Count
        Set wb = Nothing
        Set wb = Application.Workbooks(iw)
        If wb Is Nothing Then GoTo nextWb
        For isht = 1 To wb.Worksheets.Count
            Set ws = Nothing
            Set ws = wb.Worksheets(isht)
            isb = False
            If Not ws Is Nothing Then isb = OsIsBoard(ws)
            If isb Then
                res = ""
                Err.Clear
                res = OsWriteBoard(ws, d)
                If Err.Number <> 0 Then
                    res = OsSafe(wb.Name) & "|" & OsSafe(ws.Name) & ",ERROR," & Err.Number
                    Err.Clear
                End If
                st = st & "BOARD," & res & vbCrLf
                n = n + 1
            End If
        Next isht
nextWb:
    Next iw
    OsWriteFile d & "LRA-OptStream-status.txt", "VERSION," & OS_VERSION & vbCrLf & _
        "TIME," & OsNow() & vbCrLf & "BOARDS," & n & vbCrLf & st
End Sub

Private Function OsIsBoard(ws As Worksheet) As Boolean
    Dim nm As String, a1 As String
    On Error GoTo notBoard
    nm = ws.Name
    a1 = OsTxt(ws.Cells(1, 1).Value2)
    OsIsBoard = (LCase$(Right$(nm, 4)) = "full") And (a1 = "Underlying Symbol")
    Exit Function
notBoard:
    OsIsBoard = False
End Function

Private Function OsNow() As String
    OsNow = OsStamp(Now)
End Function

Private Function OsStamp(ByVal t As Date) As String
    OsStamp = Year(t) & "-" & Right$("0" & Month(t), 2) & "-" & Right$("0" & Day(t), 2) & " " & _
        Right$("0" & Hour(t), 2) & ":" & Right$("0" & Minute(t), 2) & ":" & Right$("0" & Second(t), 2)
End Function

Private Function OsCell(v As Variant, r As Long, c As Long) As Variant
    If c < 1 Then
        OsCell = Empty
    Else
        OsCell = v(r, c)
    End If
End Function

Private Function OsTxt(x As Variant) As String
    If IsError(x) Or IsEmpty(x) Or IsNull(x) Then
        OsTxt = ""
    Else
        OsTxt = Trim$(CStr(x))
    End If
End Function

Private Function OsDbl(x As Variant, ok As Boolean) As Double
    ok = False
    OsDbl = 0
    If IsError(x) Or IsEmpty(x) Or IsNull(x) Then Exit Function
    If VarType(x) = vbString Then
        If Len(Trim$(x)) = 0 Then Exit Function
        If Not IsNumeric(x) Then Exit Function
        OsDbl = Val(Replace(Trim$(x), ",", ""))
        ok = True
        Exit Function
    End If
    If IsNumeric(x) Then
        OsDbl = CDbl(x)
        ok = True
    End If
End Function

Private Function OsNum(x As Variant) As String
    Dim ok As Boolean, t As Double
    t = OsDbl(x, ok)
    If ok Then
        OsNum = OsStr(t)
    Else
        OsNum = ""
    End If
End Function

Private Function OsStr(ByVal t As Double) As String
    Dim s As String
    s = Trim$(Str$(t))
    If Left$(s, 1) = "." Then s = "0" & s
    If Left$(s, 2) = "-." Then s = "-0" & Mid$(s, 2)
    OsStr = s
End Function

Private Function OsTime(x As Variant) As String
    Dim ok As Boolean, t As Double
    t = OsDbl(x, ok)
    If ok And t > 0 Then
        OsTime = OsStamp(CDate(t))
    Else
        OsTime = OsSafe(OsTxt(x))
    End If
End Function

Private Function OsSafe(ByVal s As String) As String
    Dim ch As Variant
    For Each ch In Array("\", "/", ":", "*", "?", """", "<", ">", "|", ",", " ")
        s = Replace(s, CStr(ch), "_")
    Next ch
    OsSafe = s
End Function

Private Function OsCol(v As Variant, r As Long, nm As String, c0 As Long, c1 As Long) As Long
    Dim c As Long
    OsCol = 0
    For c = c0 To c1
        If OsTxt(v(r, c)) = nm Then
            OsCol = c
            Exit Function
        End If
    Next c
End Function

Private Function OsWriteBoard(ws As Worksheet, d As String) As String
    Dim v As Variant, ur As Range, nr As Long, nc As Long
    Dim r As Long, i As Long, j As Long, m As Long, a As Long, lo As Long, hi As Long
    Dim names As Variant, ck(0 To 7) As Long, pk(0 To 7) As Long
    Dim cStrike As Long, cProd As Long
    Dim uBid As Double, uAsk As Double, uLast As Double, uMid As Double
    Dim okB As Boolean, okA As Boolean, okL As Boolean, ok As Boolean
    Dim rowsIx() As Long, ks() As Double, k As Double, sc As Double, med As Double
    Dim best As Double, dd As Double, prod As String, ser As String, fname As String
    Dim s As String, ln As String

    Set ur = ws.UsedRange
    nr = ur.Row + ur.Rows.Count - 1
    nc = ur.Column + ur.Columns.Count - 1
    If nr < 6 Or nc < 10 Then
        OsWriteBoard = OsSafe(ws.Parent.Name) & "|" & OsSafe(ws.Name) & ",EMPTY"
        Exit Function
    End If
    v = ws.Range(ws.Cells(1, 1), ws.Cells(nr, nc)).Value2

    ' futures row: headers in row 1, values in row 2
    cProd = OsCol(v, 1, "Product", 1, nc)
    uBid = OsDbl(OsCell(v, 2, OsCol(v, 1, "Bid Price", 1, nc)), okB)
    uAsk = OsDbl(OsCell(v, 2, OsCol(v, 1, "Ask Price", 1, nc)), okA)
    uLast = OsDbl(OsCell(v, 2, OsCol(v, 1, "Last Trade Price", 1, nc)), okL)
    uMid = 0
    If okB And okA And uBid > 0 And uAsk > 0 Then
        uMid = (uBid + uAsk) / 2
    ElseIf okL And uLast > 0 Then
        uMid = uLast
    End If

    ' option columns: headers in row 5, calls left of Strike, puts right of it
    cStrike = OsCol(v, 5, "Strike", 1, nc)
    If cStrike = 0 Then
        OsWriteBoard = OsSafe(ws.Parent.Name) & "|" & OsSafe(ws.Name) & ",NOSTRIKE"
        Exit Function
    End If
    names = Array("Symbol", "Bid Qty", "Bid", "Ask", "Ask Qty", "Last", "Volume", "Settlement Price")
    For j = 0 To 7
        ck(j) = OsCol(v, 5, CStr(names(j)), 1, cStrike - 1)
        pk(j) = OsCol(v, 5, CStr(names(j)), cStrike + 1, nc)
    Next j

    ' strike rows (the sheet lists them in ascending order)
    ReDim rowsIx(1 To nr)
    ReDim ks(1 To nr)
    m = 0
    For r = 6 To nr
        k = OsDbl(v(r, cStrike), ok)
        If ok Then
            m = m + 1
            rowsIx(m) = r
            ks(m) = k
        End If
    Next r
    If m = 0 Then
        OsWriteBoard = OsSafe(ws.Parent.Name) & "|" & OsSafe(ws.Name) & ",NOROWS"
        Exit Function
    End If

    ' strike scale (natural gas lists 3.500 as 3500)
    sc = 1
    med = ks((m + 1) \ 2)
    If uMid > 0 And med > 0 Then
        If med / uMid > 30 Then sc = 10 ^ Round(Log(med / uMid) / Log(10#), 0)
    End If

    ' the strike nearest the futures price, then OS_HALF strikes each side
    a = (m + 1) \ 2
    If uMid > 0 Then
        best = -1
        For i = 1 To m
            dd = Abs(ks(i) / sc - uMid)
            If best < 0 Or dd < best Then
                best = dd
                a = i
            End If
        Next i
    End If
    lo = a - OS_HALF
    If lo < 1 Then lo = 1
    hi = a + OS_HALF
    If hi > m Then hi = m

    ' series code = option symbol before the space (G3MZ6 C3700 -> G3MZ6)
    ser = ""
    For i = lo To hi
        ser = OsTxt(OsCell(v, rowsIx(i), ck(0)))
        If Len(ser) = 0 Then ser = OsTxt(OsCell(v, rowsIx(i), pk(0)))
        If Len(ser) > 0 Then Exit For
    Next i
    If InStr(ser, " ") > 0 Then ser = Left$(ser, InStr(ser, " ") - 1)
    If Len(ser) = 0 Then ser = "X"
    prod = OsTxt(OsCell(v, 2, cProd))
    If Len(prod) = 0 Then prod = "X"
    fname = "LRA-OptStream-" & OsSafe(prod) & "-" & OsSafe(ser) & ".csv"

    s = "#LRA-OptStream," & OS_VERSION & vbCrLf
    s = s & "W," & OsNow() & "," & OsSafe(ws.Parent.Name) & "|" & OsSafe(ws.Name) & vbCrLf
    s = s & "U," & OsSafe(OsTxt(OsCell(v, 2, OsCol(v, 1, "Underlying Symbol", 1, nc)))) & "," & _
        OsSafe(OsTxt(OsCell(v, 2, OsCol(v, 1, "Exchange", 1, nc)))) & "," & OsSafe(prod) & "," & _
        OsNum(OsCell(v, 2, OsCol(v, 1, "Bid Price", 1, nc))) & "," & _
        OsNum(OsCell(v, 2, OsCol(v, 1, "Ask Price", 1, nc))) & "," & _
        OsNum(OsCell(v, 2, OsCol(v, 1, "Last Trade Price", 1, nc))) & "," & _
        OsNum(OsCell(v, 2, OsCol(v, 1, "Trade Volume", 1, nc))) & "," & _
        OsNum(OsCell(v, 2, OsCol(v, 1, "Volume Bought", 1, nc))) & "," & _
        OsNum(OsCell(v, 2, OsCol(v, 1, "Volume Sold", 1, nc))) & "," & _
        OsTime(OsCell(v, 2, OsCol(v, 1, "Update Time", 1, nc))) & "," & _
        OsNum(OsCell(v, 2, OsCol(v, 1, "Settlement Price", 1, nc))) & "," & _
        OsSafe(OsTxt(OsCell(v, 2, OsCol(v, 1, "Market Mode", 1, nc)))) & "," & _
        Trim$(Str$(sc)) & vbCrLf
    s = s & "H,strike,c_sym,c_bidq,c_bid,c_ask,c_askq,c_last,c_vol,c_settle," & _
        "p_sym,p_bidq,p_bid,p_ask,p_askq,p_last,p_vol,p_settle" & vbCrLf
    For i = lo To hi
        r = rowsIx(i)
        ln = "S," & OsStr(ks(i) / sc)
        For j = 0 To 7
            If j = 0 Then
                ln = ln & "," & OsSafe(OsTxt(OsCell(v, r, ck(j))))
            Else
                ln = ln & "," & OsNum(OsCell(v, r, ck(j)))
            End If
        Next j
        For j = 0 To 7
            If j = 0 Then
                ln = ln & "," & OsSafe(OsTxt(OsCell(v, r, pk(j))))
            Else
                ln = ln & "," & OsNum(OsCell(v, r, pk(j)))
            End If
        Next j
        s = s & ln & vbCrLf
    Next i
    s = s & "END," & (hi - lo + 1) & vbCrLf
    OsWriteFile d & fname, s

    OsWriteBoard = OsSafe(ws.Parent.Name) & "|" & OsSafe(ws.Name) & "," & OsSafe(prod) & "," & OsSafe(ser) & "," & _
        (hi - lo + 1) & "," & OsStr(uMid) & "," & _
        OsTime(OsCell(v, 2, OsCol(v, 1, "Update Time", 1, nc))) & "," & fname
End Function

Private Sub OsWriteFile(p As String, t As String)
    Dim f As Integer, tmp As String
    On Error GoTo fail
    tmp = p & ".tmp"
    f = FreeFile
    Open tmp For Output As #f
    Print #f, t;
    Close #f
    On Error Resume Next
    If Len(Dir$(p)) > 0 Then Kill p
    Name tmp As p
    Exit Sub
fail:
    Close
End Sub
