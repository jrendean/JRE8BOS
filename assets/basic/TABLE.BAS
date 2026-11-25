10 REM Integer arithmetic table for both JRE8BOS CPU platforms.
20 REM This source exceeds the old 511-byte prototype limit.
30 REM Source is stored in banks; variables stay in fixed RAM.
40 REM LOAD and edits keep the old source until a full copy succeeds.
50 REM SAVE can stream this program without a flat source buffer.
60 REM Use SAVE "BASIC\TABLE2.BAS" at Ready to make a copy.
70 REM Close the emulator only after testing the copy in that session.
80 REM Current emulator SD writes are discarded when the session closes.
90 REM A controls the row; B holds its square and C holds its cube.
100 REM Keep A at twelve or below so each cube fits a signed integer.
110 PRINT "N SQUARE CUBE"
120 A=1
130 B=A*A
140 C=B*A
150 PRINT A,B,C
160 A=A+1
170 IF A<=12 THEN 130
180 REM RUN resets variables and starts this table at the first row again.
190 PRINT "TABLE COMPLETE"
200 END
