1 REM Copyright (C) 2026 Tobias Erichsen
2 REM SPDX-License-Identifier: GPL-3.0-or-later
10 REM GEOMETRY DIAG - VDP resident geometry diagnostic
20 DIM BUF% 1400
21 DIM CODE% 64
22 DIM elapsed%(5)
23 DIM sizes%(5)
24 DIM xx%(12,9)
25 DIM yy%(12,9)
26 DIM cx%(12)
27 DIM cy%(12)
30 FOR J%=0 TO 12
40 L%=9: IF J%=12 THEN L%=4
50 cx%(J%)=RND(480)+70: cy%(J%)=RND(320)+70
60 FOR I%=0 TO L%-1
70 xx%(J%,I%)=INT(25*COS(2*PI*I%/L%))
80 yy%(J%,I%)=INT(25*SIN(2*PI*I%/L%))
90 NEXT: NEXT
100 FOR D%=0 TO 1
110 MODE 1+128*D%
120 VDU 23,0,&C0,0
130 REM Upload 13 relative object paths
140 FOR J%=0 TO 12
150 L%=9: IF J%=12 THEN L%=4
160 Q%=BUF%: X%=xx%(J%,0): Y%=yy%(J%,0): K%=0: GOSUB 700
170 FOR I%=0 TO L%-1
180 Z%=(I%+1) MOD L%
190 X%=xx%(J%,Z%)-xx%(J%,I%): Y%=yy%(J%,Z%)-yy%(J%,I%): K%=1: GOSUB 700
200 NEXT
210 U%=5000+J%: GOSUB 600
220 NEXT
230 REM Upload complete frame with absolute positions
240 Q%=BUF%: ?Q%=16: Q%=Q%+1
250 FOR J%=0 TO 12
260 REM Absolute polygon
265 L%=9: IF J%=12 THEN L%=4
270 X%=cx%(J%)+xx%(J%,0): Y%=cy%(J%)+yy%(J%,0): K%=4: GOSUB 700
272 FOR I%=1 TO L%
274 Z%=I% MOD L%: X%=cx%(J%)+xx%(J%,Z%): Y%=cy%(J%)+yy%(J%,Z%): K%=5: GOSUB 700
276 NEXT
280 NEXT
290 GOSUB 760
300 U%=5013: GOSUB 600
310 FOR H%=0 TO 2
320 Q%=BUF%
330 IF H%=0 THEN U%=5013: GOSUB 740: GOTO 410
340 ?Q%=16: Q%=Q%+1
350 FOR J%=0 TO 12
360 X%=cx%(J%): Y%=cy%(J%): K%=4: GOSUB 700
370 U%=5000+J%: GOSUB 740
380 NEXT
390 GOSUB 760
410 N%=Q%-BUF%: sizes%(D%*3+H%)=N%
420 GOSUB 800
421 CLS
422 PRINT "GEOMETRY DIAG DB=";D%;" TEST=";H%+1
423 IF H%=0 THEN PRINT "Complete frame buffer"
424 IF H%=1 THEN PRINT "Individual object buffers"
425 IF H%=2 THEN PRINT "Moving object buffers"
426 PRINT "Key: preview / key: benchmark / key: next"
427 IF D%=1 THEN VDU 23,0,&C3
428 key%=GET
430 CALL CODE%
431 REM Allow queued drawing to finish before visual inspection
432 pause%=TIME: REPEAT UNTIL TIME-pause%>=100
433 key%=GET
434 REM Preview key starts timed run
440 T%=TIME
450 FOR F%=1 TO 100
460 IF H%=2 THEN GOSUB 550
470 CALL CODE%
480 NEXT
490 elapsed%(D%*3+H%)=TIME-T%
491 REM Keep final image visible until key press
492 pause%=TIME: REPEAT UNTIL TIME-pause%>=100
493 key%=GET
500 NEXT
510 FOR U%=5000 TO 5013: VDU 23,0,&A0,U%;2: NEXT
520 NEXT
530 GOTO 900
550 REM Patch X coordinates in outgoing MOVE commands
560 FOR J%=0 TO 12
570 X%=cx%(J%)+(F% MOD 40)-20: Q%=BUF%+1+12*J%
580 Q%?2=X% AND 255: Q%?3=(X% AND &FF00) DIV 256
590 NEXT: RETURN
600 REM Upload BUF% through Q%-1, outside timing
610 N%=Q%-BUF%
620 VDU 23,0,&A0,U%;2
630 VDU 23,0,&A0,U%;0,N%;
640 GOSUB 800: CALL CODE%: RETURN
700 ?Q%=25: Q%?1=K%: Q%?2=X% AND 255: Q%?3=(X% AND &FF00) DIV 256
710 Q%?4=Y% AND 255: Q%?5=(Y% AND &FF00) DIV 256: Q%=Q%+6: RETURN
740 ?Q%=23: Q%?1=0: Q%?2=&A0: Q%?3=U% AND 255: Q%?4=U% DIV 256: Q%?5=1: Q%=Q%+6: RETURN
760 IF D%=1 THEN ?Q%=23: Q%?1=0: Q%?2=&C3: Q%=Q%+3
770 RETURN
800 Q%=CODE%: RESTORE 880
810 FOR I%=1 TO 8: READ B%: ?Q%=B%: Q%=Q%+1: NEXT
820 ?Q%=&21: Q%=Q%+1: A%=BUF%: GOSUB 860
830 ?Q%=&01: Q%=Q%+1: A%=N%: GOSUB 860
840 FOR I%=1 TO 11: READ B%: ?Q%=B%: Q%=Q%+1: NEXT
850 RETURN
860 ?Q%=A% AND 255: Q%?1=(A% DIV 256) AND 255
870 Q%?2=(A% DIV 65536) AND 255: Q%=Q%+3: RETURN
880 DATA &F5,&C5,&D5,&E5,&DD,&E5,&FD,&E5
890 DATA &49,&DF,&FD,&E1,&DD,&E1,&E1,&D1,&C1,&F1,&C9
900 MODE 0
910 PRINT "GEOMETRY DIAG: 112 lines, 100 frames/test"
920 PRINT "DB Test Bytes Seconds FPS"
930 FOR D%=0 TO 1: FOR H%=0 TO 2
940 J%=D%*3+H%: E%=elapsed%(J%): PRINT D%;" ";H%+1;" ";sizes%(J%);" ";E%/100;" ";: IF E%>0 THEN PRINT 10000/E% ELSE PRINT "<0.01s"
950 NEXT: NEXT: END
