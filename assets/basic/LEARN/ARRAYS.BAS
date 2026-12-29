10 REM Arrays are explicitly DIMensioned and indexed from zero.
20 A=99:DIM A(5)
30 FOR I=0 TO 5
40 READ A(I)
50 NEXT I
60 S=0
70 FOR I=0 TO 5:S=S+A(I):NEXT I
80 PRINT "ARRAY SUM=";S
90 PRINT "ENDS=";A(0);",";A(5)
100 PRINT "SCALAR A=";A
110 DIM Grid%(1,2)
120 Grid%(0,0)=3:Grid%(1,2)=7
130 PRINT "CORNERS=";Grid%(0,0);",";Grid%(1,2)
140 END
200 DATA 1,2,3,4,5,6
