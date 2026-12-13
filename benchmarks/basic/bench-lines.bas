1 REM Copyright (C) 2026 Tobias Erichsen
2 REM SPDX-License-Identifier: GPL-3.0-or-later
10 MODE 129
20 VDU 23,0,&C0,0
30 DIM X%(112),Y%(112),U%(112),V%(112)
40 FOR I%=1 TO 112
50 X%(I%)=RND(600)-1
60 Y%(I%)=RND(440)-1
70 U%(I%)=X%(I%)+30
80 V%(I%)=Y%(I%)+30
90 NEXT
100 T%=TIME
110 FOR F%=1 TO 100
120 CLG
130 FOR I%=1 TO 112
140 MOVE X%(I%),Y%(I%)
150 DRAW U%(I%),V%(I%)
160 NEXT
170 VDU 23,0,&C3
180 NEXT
190 E%=TIME-T%
200 MODE 0
210 PRINT "Time: ";E%/100;" seconds"
220 PRINT "FPS: ";10000/E%
230 PRINT "Lines/sec: ";1120000/E%
240 END
