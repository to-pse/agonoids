1 REM Copyright (C) 2026 Tobias Erichsen
2 REM SPDX-License-Identifier: GPL-3.0-or-later
10 REM OBJECT SCALE - VDP object scaling, double buffered
20 DIM BUF% 800
21 DIM CODE% 64
22 DIM FR% 32000
23 DIM xx%(8),yy%(8),cx%(63),cy%(63)
24 DIM elapsed%(13),sizes%(13)
25 DIM counts%(6)
30 RESTORE 1000: FOR I%=0 TO 6: READ counts%(I%): NEXT
40 FOR I%=0 TO 8
50 xx%(I%)=INT(18*COS(2*PI*I%/9))
60 yy%(I%)=INT(18*SIN(2*PI*I%/9))
70 NEXT
80 FOR D%=0 TO 1
90 M%=129: W%=640: H%=480
100 IF D%=1 THEN M%=145: W%=800: H%=600
110 MODE M%: VDU 23,0,&C0,0
120 REM One shared relative polygon buffer
130 Q%=BUF%: X%=xx%(0): Y%=yy%(0): K%=0: GOSUB 700
140 FOR I%=0 TO 8
150 Z%=(I%+1) MOD 9
160 X%=xx%(Z%)-xx%(I%): Y%=yy%(Z%)-yy%(I%): K%=1: GOSUB 700
170 NEXT
180 U%=5000: N%=Q%-BUF%
190 VDU 23,0,&A0,U%;2
200 VDU 23,0,&A0,U%;0,N%;
210 A%=BUF%: GOSUB 800: CALL CODE%
220 FOR S%=0 TO 6
230 O%=counts%(S%): N%=4+12*O%
240 REM Grid positions; each object moves independently
250 FOR J%=0 TO O%-1
260 cx%(J%)=(2*(J% MOD 8)+1)*W% DIV 16
270 cy%(J%)=(2*(J% DIV 8)+1)*H% DIV 16
280 NEXT
290 REM Build 40 frames in eZ80 RAM before timing
300 FOR F%=0 TO 39
310 Q%=FR%+F%*N%: ?Q%=16: Q%=Q%+1
320 FOR J%=0 TO O%-1
330 P%=(F%+J%*3) MOD 40
340 X%=cx%(J%)+ABS(P%-20)-10
350 Y%=cy%(J%)+ABS(((F%+J%*7) MOD 40)-20)-10
360 K%=4: GOSUB 700: GOSUB 740
370 NEXT
380 ?Q%=23: Q%?1=0: Q%?2=&C3
390 NEXT
400 CLS: PRINT "OBJECT SCALE MODE ";M%;" OBJECTS ";O%
410 PRINT "SPACE/KEY: start   ESC: results"
420 VDU 23,0,&C3
430 key%=GET: IF key%=27 THEN GOTO 900
440 A%=FR%: GOSUB 800
450 REM Preview one frame before timing
460 CALL CODE%: pause%=TIME: REPEAT UNTIL TIME-pause%>=50
470 T%=TIME
480 FOR F%=0 TO 199
490 A%=FR%+(F% MOD 40)*N%: Q%=CODE%+9: GOSUB 860
500 CALL CODE%
510 NEXT
520 E%=TIME-T%: elapsed%(D%*7+S%)=E%: sizes%(D%*7+S%)=N%
530 pause%=TIME: REPEAT UNTIL TIME-pause%>=50
540 CLS: PRINT "MODE ";M%;" OBJECTS ";O%
550 PRINT "FPS ";: IF E%>0 THEN PRINT 20000/E% ELSE PRINT "N/A"
560 PRINT "Key: next   ESC: results": VDU 23,0,&C3
570 key%=GET: IF key%=27 THEN GOTO 900
580 NEXT
590 VDU 23,0,&A0,5000;2
600 NEXT: GOTO 900
700 ?Q%=25: Q%?1=K%: Q%?2=X% AND 255: Q%?3=(X% AND &FF00) DIV 256
710 Q%?4=Y% AND 255: Q%?5=(Y% AND &FF00) DIV 256: Q%=Q%+6: RETURN
740 ?Q%=23: Q%?1=0: Q%?2=&A0: Q%?3=U% AND 255: Q%?4=U% DIV 256: Q%?5=1: Q%=Q%+6: RETURN
800 Q%=CODE%: RESTORE 880
810 FOR I%=1 TO 8: READ B%: ?Q%=B%: Q%=Q%+1: NEXT
820 ?Q%=&21: Q%=Q%+1: GOSUB 860
830 ?Q%=&01: Q%=Q%+1: A%=N%: GOSUB 860
840 FOR I%=1 TO 11: READ B%: ?Q%=B%: Q%=Q%+1: NEXT
850 RETURN
860 ?Q%=A% AND 255: Q%?1=(A% DIV 256) AND 255
870 Q%?2=(A% DIV 65536) AND 255: Q%=Q%+3: RETURN
880 DATA &F5,&C5,&D5,&E5,&DD,&E5,&FD,&E5
890 DATA &49,&DF,&FD,&E1,&DD,&E1,&E1,&D1,&C1,&F1,&C9
900 VDU 23,0,&A0,5000;2
910 MODE 0: PRINT "OBJECT SCALE: 200 frames/test, DB on"
920 PRINT "Mode Obj Lines Bytes Sec FPS"
930 RESTORE 1000: FOR D%=0 TO 1: FOR S%=0 TO 6
940 J%=D%*7+S%: E%=elapsed%(J%): O%=counts%(S%)
950 IF E%>0 THEN PRINT 129+16*D%;" ";O%;" ";9*O%;" ";sizes%(J%);" ";E%/100;" ";20000/E%
960 NEXT: NEXT: END
1000 DATA 8,13,16,24,32,48,64
