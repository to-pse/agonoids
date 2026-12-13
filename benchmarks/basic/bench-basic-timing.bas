1 REM Copyright (C) 2026 Tobias Erichsen
2 REM SPDX-License-Identifier: GPL-3.0-or-later
10 REM Benchmark BASIC TIMING - BBC BASIC V ADL only
20 MODE 129
30 VDU 23,0,&C0,0
40 DIM BUF% 1400, CODE% 64
50 Q%=BUF%: ?Q%=16: Q%=Q%+1
60 FOR I%=1 TO 112
70 X%=RND(600)-1: Y%=RND(440)-1
80 K%=4: GOSUB 400
90 X%=X%+30: Y%=Y%+30: K%=5: GOSUB 400
100 NEXT
110 ?Q%=23: Q%?1=0: Q%?2=&C3: Q%=Q%+3
120 N%=Q%-BUF%
130 REM ADL machine code: preserve registers, send block
140 Q%=CODE%
150 FOR I%=1 TO 8: READ B%: ?Q%=B%: Q%=Q%+1: NEXT
160 ?Q%=&21: Q%=Q%+1: A%=BUF%: GOSUB 450
170 ?Q%=&01: Q%=Q%+1: A%=N%: GOSUB 450
180 FOR I%=1 TO 11: READ B%: ?Q%=B%: Q%=Q%+1: NEXT
190 DATA &F5,&C5,&D5,&E5,&DD,&E5,&FD,&E5
200 DATA &49,&DF,&FD,&E1,&DD,&E1,&E1,&D1,&C1,&F1,&C9
330 T%=TIME
340 FOR F%=1 TO 100: CALL CODE%: NEXT
350 E%=TIME-T%
360 MODE 0
370 PRINT "Time: ";E%/100;" seconds": PRINT "FPS: ";10000/E%: PRINT "Lines/sec: ";1120000/E%
380 PRINT "Bytes/frame: ";N%: END
400 ?Q%=25: Q%?1=K%: Q%?2=X% AND 255: Q%?3=X% DIV 256
410 Q%?4=Y% AND 255: Q%?5=Y% DIV 256: Q%=Q%+6: RETURN
450 ?Q%=A% AND 255: Q%?1=(A% DIV 256) AND 255
460 Q%?2=(A% DIV 65536) AND 255: Q%=Q%+3: RETURN
