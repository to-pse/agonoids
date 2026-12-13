1 REM Copyright (C) 2026 Tobias Erichsen
2 REM SPDX-License-Identifier: GPL-3.0-or-later
10 REM POLYGONS - connected polygons versus separate lines
20 DIM BUF% 1400
21 DIM CODE% 64
22 DIM elapsed%(3)
23 DIM sizes%(3)
24 DIM xx%(12,9)
25 DIM yy%(12,9)
30 FOR J%=0 TO 12
40 L%=9: IF J%=12 THEN L%=4
50 X%=RND(500)+60: Y%=RND(340)+60
60 FOR I%=0 TO L%-1
70 xx%(J%,I%)=X%+INT(25*COS(2*PI*I%/L%))
80 yy%(J%,I%)=Y%+INT(25*SIN(2*PI*I%/L%))
90 NEXT: NEXT
100 FOR D%=0 TO 1
110 MODE 1+128*D%
120 VDU 23,0,&C0,0
130 FOR H%=0 TO 1
140 Q%=BUF%: ?Q%=16: Q%=Q%+1
150 FOR J%=0 TO 12
160 L%=9: IF J%=12 THEN L%=4
170 FOR I%=0 TO L%-1
180 IF H%=0 OR I%=0 THEN X%=xx%(J%,I%): Y%=yy%(J%,I%): K%=4: GOSUB 400
190 Z%=(I%+1) MOD L%
200 X%=xx%(J%,Z%): Y%=yy%(J%,Z%): K%=5: GOSUB 400
210 NEXT: NEXT
220 IF D%=1 THEN ?Q%=23: Q%?1=0: Q%?2=&C3: Q%=Q%+3
230 N%=Q%-BUF%: sizes%(D%*2+H%)=N%
240 Q%=CODE%: RESTORE 500
250 FOR I%=1 TO 8: READ B%: ?Q%=B%: Q%=Q%+1: NEXT
260 ?Q%=&21: Q%=Q%+1: A%=BUF%: GOSUB 450
270 ?Q%=&01: Q%=Q%+1: A%=N%: GOSUB 450
280 FOR I%=1 TO 11: READ B%: ?Q%=B%: Q%=Q%+1: NEXT
290 CALL CODE%
300 T%=TIME
310 FOR F%=1 TO 100: CALL CODE%: NEXT
320 elapsed%(D%*2+H%)=TIME-T%
330 NEXT: NEXT
340 MODE 0
350 PRINT "POLYGONS: 112 lines, 100 frames/test"
360 PRINT "DB Path Bytes Seconds FPS"
370 FOR D%=0 TO 1: FOR H%=0 TO 1
380 J%=D%*2+H%: E%=elapsed%(J%): PRINT D%;" ";H%;" ";sizes%(J%);" ";E%/100;" ";: IF E%>0 THEN PRINT 10000/E% ELSE PRINT "<0.01s"
390 NEXT: NEXT: END
400 ?Q%=25: Q%?1=K%: Q%?2=X% AND 255: Q%?3=X% DIV 256
410 Q%?4=Y% AND 255: Q%?5=Y% DIV 256: Q%=Q%+6: RETURN
450 ?Q%=A% AND 255: Q%?1=(A% DIV 256) AND 255
460 Q%?2=(A% DIV 65536) AND 255: Q%=Q%+3: RETURN
500 DATA &F5,&C5,&D5,&E5,&DD,&E5,&FD,&E5
510 DATA &49,&DF,&FD,&E1,&DD,&E1,&E1,&D1,&C1,&F1,&C9
