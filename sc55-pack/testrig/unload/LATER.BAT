@ECHO OFF
REM LATER - test rig (SBEMU /U): SBEMU, then HOOK2D.COM (a TSR hooking INT 2Dh after it), then SBEMU /U: it must
REM refuse (errorlevel 1, "hooked after SBEMU by HOOK2D") and change nothing: the SB still answers (DSP reset in
REM protected mode), SBDIAG still finds SBEMU, MEM is the same before and after the refused /U. Last line PASS/FAIL.
C:
CD \NUKEDSB
CALL SETUP C > NUL
ECHO == later > C:\RESULT.LOG
CALL C:\SC55\SC55.BAT > C:\SBOUT.TXT
C:\HOOK2D >> C:\RESULT.LOG
MEM /C > C:\M0.TXT
C:\SC55\SBEMU /U >> C:\RESULT.LOG
IF NOT ERRORLEVEL 1 GOTO BAD
MEM /C > C:\M1.TXT
FC C:\M0.TXT C:\M1.TXT > NUL
IF ERRORLEVEL 1 GOTO BAD
C:\DSPCHKP >> C:\RESULT.LOG
IF NOT ERRORLEVEL 1 GOTO BAD
C:\SC55\SBDIAG > C:\DIAG.TXT
FIND "Nothing measured" C:\DIAG.TXT > NUL
IF ERRORLEVEL 1 GOTO BAD
FIND /C "SBEMU" C:\M1.TXT >> C:\RESULT.LOG
ECHO PASS >> C:\RESULT.LOG
GOTO END
:BAD
TYPE C:\SBOUT.TXT >> C:\RESULT.LOG
ECHO FAIL >> C:\RESULT.LOG
:END
