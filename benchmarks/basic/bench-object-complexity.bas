1 REM Copyright (C) 2026 Tobias Erichsen
2 REM SPDX-License-Identifier: GPL-3.0-or-later
10 REM OBJECT COMPLEXITY - object count, polygon complexity and radius
20 DIM BUF% 800
21 DIM CODE% 64
22 DIM FR% 32000
23 DIM xx%(17),yy%(17),cx%(63),cy%(63)
24 DIM elapsed%(14,1),sizes%(14)
25 DIM counts%(14),edges%(14),rad%(14)
30 RESTORE 1000: FOR S%=0 TO 14: READ counts%(S%),edges%(S%),rad%(S%): NEXT
80 FOR D%=0 TO 1
90 M%=1+128*D%: W%=640: H%=480
110 MODE M%: VDU 23,0,&C0,0
120 FOR S%=0 TO 14
125 O%=counts%(S%): L%=edges%(S%): R%=rad%(S%)
130 FOR I%=0 TO L%-1
140 xx%(I%)=INT(R%*COS(2*PI*I%/L%)): yy%(I%)=INT(R%*SIN(2*PI*I%/L%))
150 NEXT
155 Q%=BUF%: X%=xx%(0): Y%=yy%(0): K%=0: GOSUB 700
160 FOR I%=0 TO L%-1
165 Z%=(I%+1) MOD L%
170 X%=xx%(Z%)-xx%(I%): Y%=yy%(Z%)-yy%(I%): K%=1: GOSUB 700
175 NEXT
180 U%=5000: N%=Q%-BUF%
190 VDU 23,0,&A0,U%;2
200 VDU 23,0,&A0,U%;0,N%;
210 A%=BUF%: GOSUB 800: CALL CODE%
230 N%=1+12*O%+3*D%: sizes%(S%)=N%
250 FOR J%=0 TO O%-1
260 cx%(J%)=(2*(J% MOD 8)+1)*W% DIV 16
270 cy%(J%)=(2*(J% DIV 8)+1)*H% DIV 8
280 NEXT
300 FOR F%=0 TO 39
310 Q%=FR%+F%*N%: ?Q%=16: Q%=Q%+1
320 FOR J%=0 TO O%-1
330 P%=(F%+J%*3) MOD 40
340 X%=cx%(J%)+ABS(P%-20)-10
350 Y%=cy%(J%)+ABS(((F%+J%*7) MOD 40)-20)-10
360 K%=4: GOSUB 700: GOSUB 740
370 NEXT
380 IF D%=1 THEN ?Q%=23: Q%?1=0: Q%?2=&C3
390 NEXT
400 CLS: PRINT "OBJECT COMPLEXITY DB ";D%;" OBJ ";O%;" EDGES ";L%;" R ";R%
420 IF D%=1 THEN VDU 23,0,&C3
440 A%=FR%: GOSUB 800
460 CALL CODE%
470 T%=TIME
480 FOR F%=0 TO 199
490 A%=FR%+(F% MOD 40)*N%: Q%=CODE%+9: GOSUB 860
500 CALL CODE%
510 NEXT
520 elapsed%(S%,D%)=TIME-T%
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
900 MODE 0: PRINT "OBJECT COMPLEXITY: 640x480, 200 frames/test"
910 PRINT "Obj Edges Radius Lines BytesDB FPS-noDB FPS-DB"
920 FOR S%=0 TO 14
930 PRINT counts%(S%);" ";edges%(S%);" ";rad%(S%);" ";counts%(S%)*edges%(S%);" ";sizes%(S%);" ";
940 FOR D%=0 TO 1: E%=elapsed%(S%,D%)
950 IF E%>0 THEN PRINT INT(200000/E%+0.5)/10;" ";
955 IF E%=0 THEN PRINT "n/a ";
960 NEXT: PRINT: NEXT: END
1000 DATA 24,9,18,25,9,18,26,9,18,27,9,18,28,9,18
1010 DATA 29,9,18,30,9,18,31,9,18,32,9,18
1020 DATA 32,4,18,32,18,18,32,9,6,32,9,30,24,9,6,24,9,30
