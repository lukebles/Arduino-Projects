// Implementazione di SharpBasic1500; la tabella viene inserita qui.
#include "SharpBasic1500.h"
#include <stdio.h>
#include <string.h>

/*
  Pocket Tools for SHARP Pocket Computers, www.pocketmuseum.com.
  Authors: 2001-2005 Joachim Bohs;
  2010-2013 Norbert Roll, Manfred Nosswitz, Olivier De Smet;
  2013-2020 Torsten Muecker.
  You may not use any code from the "Pocket Tools for SHARP Pocket Computers"
  project if you do not name the original authors in the code and
  documentation or if you remove this notice or the following function.
*/

namespace SharpBasic1500 {

const char *attribuzione() {
  return "Pocket Tools 2.1: Joachim Bohs; Norbert Roll; Manfred Nosswitz; "
         "Olivier De Smet; Torsten Muecker. www.pocketmuseum.com";
}

void PrintVersion() {
  puts("SharpBasic1500 2.1, porting ESP32 / C++ del 2026-11-09");
  puts(attribuzione());
  puts("This is free software. There is NO warranty;");
  puts("not even for MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.");
}

namespace {

struct Token {
  const char *testo;
  uint16_t codice;
  bool estensione;
};

static const Token token[] = {
  {"ABS", 0xF170, false},
  {"ACS", 0xF174, false},
  {"AND", 0xF150, false},
  {"AREAD", 0xF180, false},
  {"ARUN", 0xF181, false},
  {"ASC", 0xF160, false},
  {"ASN", 0xF173, false},
  {"ATN", 0xF175, false},
  {"BEEP", 0xF182, false},
  {"BREAK", 0xF0B3, false},
  {"CALL", 0xF18A, false},
  {"CHAIN", 0xF0B2, false},
  {"CHR$", 0xF163, false},
  {"CLEAR", 0xF187, false},
  {"CLOAD", 0xF089, false},
  {"COM$", 0xE858, false},
  {"CONT", 0xF183, false},
  {"COS", 0xF17E, false},
  {"CSAVE", 0xF095, false},
  {"CSIZE", 0xE680, false},
  {"DATA", 0xF18D, false},
  {"DEG", 0xF165, false},
  {"DEGREE", 0xF18C, false},
  {"DEV$", 0xE857, false},
  {"DIM", 0xF18B, false},
  {"DMS", 0xF166, false},
  {"DTE", 0xE884, false},
  {"END", 0xF18E, false},
  {"ERROR", 0xF1B4, false},
  {"EXP", 0xF178, false},
  {"FEED", 0xF0B0, false},
  {"FOR", 0xF1A5, false},
  {"GCURSOR", 0xF093, false},
  {"GLCURSOR", 0xE682, false},
  {"GOSUB", 0xF194, false},
  {"GOTO", 0xF192, false},
  {"GPRINT", 0xF09F, false},
  {"GRAD", 0xF186, false},
  {"GRAPH", 0xE681, false},
  {"IF", 0xF196, false},
  {"INKEY$", 0xF15C, false},
  {"INPUT", 0xF091, false},
  {"INSTAT", 0xE859, false},
  {"INT", 0xF171, false},
  {"LCURSOR", 0xE683, false},
  {"LEFT$", 0xF17A, false},
  {"LEN", 0xF164, false},
  {"LET", 0xF198, false},
  {"LF", 0xF0B6, false},
  {"LINE", 0xF0B7, false},
  {"LIST", 0xF090, false},
  {"LLIST", 0xF0B8, false},
  {"LN", 0xF176, false},
  {"LOCK", 0xF1B5, false},
  {"LOG", 0xF177, false},
  {"LPRINT", 0xF0B9, false},
  {"MEM", 0xF158, false},
  {"MERGE", 0xF08F, false},
  {"MID$", 0xF17B, false},
  {"NEW", 0xF19B, false},
  {"NEXT", 0xF19A, false},
  {"NOT", 0xF16D, false},
  {"OFF", 0xF19E, false},
  {"ON", 0xF19C, false},
  {"OPN", 0xF19D, false},
  {"OR", 0xF151, false},
  {"OUTSTAT", 0xE880, false},
  {"PAUSE", 0xF1A2, false},
  {"PEEK", 0xF16F, false},
  {"PEEK#", 0xF16E, false},
  {"PI", 0xF15D, false},
  {"POINT", 0xF168, false},
  {"POKE", 0xF1A1, false},
  {"POKE#", 0xF1A0, false},
  {"PRINT", 0xF097, false},
  {"RADIAN", 0xF1AA, false},
  {"RANDOM", 0xF1A8, false},
  {"READ", 0xF1A6, false},
  {"REM", 0xF1AB, false},
  {"RESTORE", 0xF1A7, false},
  {"RETURN", 0xF199, false},
  {"RIGHT$", 0xF172, false},
  {"RINKEY$", 0xE85A, false},
  {"RLINE", 0xF0BA, false},
  {"RMT", 0xE7A9, false},
  {"RND", 0xF17C, false},
  {"ROTATE", 0xE685, false},
  {"RUN", 0xF1A4, false},
  {"SETCOM", 0xE882, false},
  {"SETDEV", 0xE886, false},
  {"SGN", 0xF179, false},
  {"SIN", 0xF17D, false},
  {"SORGN", 0xE684, false},
  {"SPACE$", 0xF061, false},
  {"SQR", 0xF16B, false},
  {"STATUS", 0xF167, false},
  {"STEP", 0xF1AD, false},
  {"STOP", 0xF1AC, false},
  {"STR$", 0xF161, false},
  {"TAB", 0xF0BB, false},
  {"TAN", 0xF17F, false},
  {"TERMINAL", 0xE883, false},
  {"TEST", 0xF0BC, false},
  {"TEXT", 0xE686, false},
  {"THEN", 0xF1AE, false},
  {"TIME", 0xF15B, false},
  {"TO", 0xF1B1, false},
  {"TRANSMIT", 0xE885, false},
  {"TROFF", 0xF1B0, false},
  {"TRON", 0xF1AF, false},
  {"UNLOCK", 0xF1B6, false},
  {"USING", 0xF085, false},
  {"VAL", 0xF162, false},
  {"WAIT", 0xF1B3, false},
  {"ZONE", 0xF0B4, false},
  {"APPEND", 0xF0C0, true},
  {"CHANGE", 0xF0C1, true},
  {"DELETE", 0xF0C2, true},
  {"ERASE", 0xF0C3, true},
  {"FIND", 0xF0C4, true},
  {"KEEP", 0xF0C5, true},
  {"LINK", 0xF0CA, true},
  {"PLIST", 0xF0C6, true},
  {"PLAST", 0xF0C9, true},
  {"PROGRAM", 0xF0C7, true},
  {"RENUMBER", 0xF0C8, true},
  {"SPLIT", 0xF0CB, true},
  {"FLOAD", 0xE180, true},
  {"FSAVE", 0xE181, true},
  {"FCHAIN", 0xE182, true},
  {"VERIFY", 0xE183, true},
  {"CLR", 0xE2C0, true},
  {"DEC", 0xF070, true},
  {"ERL", 0xF053, true},
  {"ERN", 0xF052, true},
  {"FRC", 0xE271, true},
  {"FRE", 0xE250, true},
  {"HEX$", 0xF071, true},
  {"INSTR", 0xE273, true},
  {"PGM", 0xE251, true},
  {"PSIZE", 0xE252, true},
  {"PURGE", 0xE2C1, true},
  {"REDIM", 0xE2C2, true},
  {"RESUME", 0xE2C3, true},
  {"STRING$", 0xE272, true},
  {"SWAP", 0xE2C4, true},
  {"VKEEP", 0xE253, true},
  {"VLIST", 0xE2C5, true},
  {"AVGX", 0xE350, true},
  {"AVGY", 0xE351, true},
  {"CLEN", 0xE360, true},
  {"CONVL$", 0xE363, true},
  {"CONVS$", 0xE364, true},
  {"CONV", 0xE362, true},
  {"CORR", 0xE352, true},
  {"ENTER", 0xE3D0, true},
  {"ELAST", 0xE35F, true},
  {"ELINE", 0xE361, true},
  {"ELIST$", 0xE365, true},
  {"GRA", 0xE353, true},
  {"STATON", 0xE3C0, true},
  {"STATOFF", 0xE3C1, true},
  {"STATCLR", 0xE3C2, true},
  {"STATIN", 0xE3C3, true},
  {"STATOUT", 0xE3C4, true},
  {"STAT", 0xE370, true},
  {"SDNX", 0xE354, true},
  {"SDNY", 0xE355, true},
  {"SDVX", 0xE357, true},
  {"SDVY", 0xE358, true},
  {"STX", 0xE371, true},
  {"STY", 0xE372, true},
  {"SEG", 0xE356, true},
  {"CASE", 0xF0D3, true},
  {"DEFFN", 0xF0D2, true},
  {"DO", 0xF0D4, true},
  {"EXIT", 0xF0CE, true},
  {"ELSE", 0xF0CF, true},
  {"FN", 0xF06F, true},
  {"GSB", 0xF0AF, true},
  {"LOOP", 0xF0D5, true},
  {"ROUND", 0xF07C, true},
  {"SELECT", 0xF0D0, true},
  {"SUBEND", 0xF0D9, true},
  {"SUBCLR", 0xF0DA, true},
  {"SUB", 0xF0D8, true},
  {"WHILE", 0xF0D6, true},
  {"IF#", 0xF0CC, true},
  {"INTEGRAL", 0xF07D, true},
  {"ENDIF", 0xF0CD, true},
  {"ENDSELECT", 0xF0D1, true},
  // CLS, COLOR e CURSOR sono standard PC-1500/CE-150 anche se bas2img
  // li elenca nel gruppo dell'interfaccia video IWS.
  {"CLS", 0xF088, false},
  {"COLOR", 0xF0B5, false},
  {"CONSOLE", 0xF0B1, true},
  {"CURSOR", 0xF084, false},
  {"DIR", 0xF0E0, true},
  {"DEZ", 0xF070, true},
  {"GCLS", 0xF0E1, true},
  {"GVCURSOR", 0xF093, true},
  {"GVPRINT", 0xF09F, true},
  {"HCURSOR", 0xF054, true},
  {"HPCURSOR", 0xF055, true},
  {"KEY", 0xF0E2, true},
  {"REPKEY", 0xF0C3, true},
  {"SLEEP", 0xF0E7, true},
  {"VCURSOR", 0xF056, true},
  {"VPCURSOR", 0xF050, true},
  {"QVERIFY", 0xF083, true},
  {"CREATE", 0xF0C0, true},
  {"EDIT", 0xF0DE, true},
  {"FETCH", 0xF0C6, true},
  {"MODUL", 0xF0C7, true},
  {"OLD", 0xF0C5, true},
  {"QLOAD", 0xF080, true},
  {"QSAVE", 0xF081, true},
  {"RENUM", 0xF0C8, true},
  {"BYE", 0xF0A0, true},
  {"CATALOG", 0xF0A1, true},
  {"CHECK", 0xF0A2, true},
  {"COPY", 0xF0A3, true},
  {"DEEK", 0xF07B, true},
  {"DOKE", 0xF0AB, true},
  {"EXCHANGE", 0xF0A4, true},
  {"FAC", 0xF075, true},
  {"HELP", 0xF0A5, true},
  {"INPT", 0xF0A6, true},
  {"MOVE", 0xF0A7, true},
  {"NAME$", 0xF07A, true},
  {"RPU", 0xF0AC, true},
  {"SPU", 0xF0AD, true},
  {"SEARCH", 0xF0A8, true},
  {"SEEK", 0xF0A9, true},
  {"SORT", 0xF0AA, true},
  {"SECONDS", 0xE302, true},
  {"PRON", 0xE304, true},
  {"ZEIT$", 0xE35E, true},
  {"FRAC", 0xE360, true},
  {"BINDEC", 0xE362, true},
  {"BINSTR$", 0xE363, true},
  {"GET", 0xE380, true},
  {"INVERT", 0xE381, true},
  {"PWROFF", 0xE382, true},
  {"REPEAT", 0xE383, true},
  {"UNTIL", 0xE384, true},
  {"WEND", 0xE386, true},
  {"JAHR", 0xE389, true},
  {"LOOPEND", 0xE38A, true},
  {"MAL", 0xE38C, true},
  {"INC", 0xE38D, true},
  {"CLOCK", 0xE392, true},
  {"POP", 0xE393, true},
  {"INITLOOP", 0xE394, true},
  {"TTIME$", 0xF05E, true},
  {"INV", 0xF080, true},
  {"FACT", 0xF061, true},
  {"MBS", 0xF083, true},
  {"MCL", 0xF0A6, true},
  {"FCSAVE", 0xF0A2, true},
  {"FCLOAD", 0xF0A1, true},
  {"FMERGE", 0xF0A3, true},
  {"FVERIFY", 0xF0A4, true},
  {"AUTORANGE", 0xE384, true},
  {"BUFFER", 0xE363, true},
  {"BUFLEN", 0xE350, true},
  {"BUFINIT", 0xE3A1, true},
  {"BUFNUM", 0xE351, true},
  {"BUFREAD", 0xE3A3, true},
  {"BUFOPEN", 0xE3A4, true},
  {"BUFWRITE", 0xE3A5, true},
  {"BUFRANGE", 0xE364, true},
  {"CHA", 0xE361, true},
  {"COM", 0xE3AE, true},
  {"DBUFINIT", 0xE3AB, true},
  {"INCHA", 0xE386, true},
  {"INIT", 0xE390, true},
  {"INSCAN", 0xE3AA, true},
  {"INFUNCTION", 0xE399, true},
  {"LOADBUFFER", 0xE3A6, true},
  {"MCON", 0xE38A, true},
  {"MCOFF", 0xE38B, true},
  {"MULTIMETER", 0xE39B, true},
  {"OUTCHA", 0xE382, true},
  {"OUTSCREEN", 0xE393, true},
  {"PREHIST", 0xE355, true},
  {"POSITION", 0xE356, true},
  {"PLOT", 0xE39A, true},
  {"RANGE", 0xE362, true},
  {"RELAY", 0xE39D, true},
  {"ROM#", 0xE357, true},
  {"SWITCH", 0xE380, true},
  {"SCANTIME", 0xE353, true},
  {"SCREEN", 0xE381, true},
  {"SETRANGE", 0xE389, true},
  {"SETTRIGGER", 0xE395, true},
  {"SETPREHIST", 0xE397, true},
  {"TRIGGER", 0xE354, true},
  {"TRANSREC", 0xE39C, true},
  {"POSTLOAD", 0xF0FC, true},
  {"RVSLOAD", 0xF0FB, true},
};

static const Token alias[] = {
  {"A.", 0xF180, false},
  {"AB.", 0xF170, false},
  {"AC.", 0xF174, false},
  {"AN.", 0xF150, false},
  {"AR.", 0xF180, false},
  {"AR.#", 0xF180, false},
  {"AR.$", 0xF180, false},
  {"ARE.", 0xF180, false},
  {"ARE.#", 0xF180, false},
  {"ARE.$", 0xF180, false},
  {"AREA.", 0xF180, false},
  {"AREA.#", 0xF180, false},
  {"AREA.$", 0xF180, false},
  {"ARU.", 0xF181, false},
  {"AS.", 0xF160, false},
  {"AT.", 0xF175, false},
  {"B.", 0xF182, false},
  {"B.#", 0xF182, false},
  {"B.$", 0xF182, false},
  {"BE.", 0xF182, false},
  {"BE.#", 0xF182, false},
  {"BE.$", 0xF182, false},
  {"BEE.", 0xF182, false},
  {"BEE.#", 0xF182, false},
  {"BEE.$", 0xF182, false},
  {"C.", 0xF183, false},
  {"C.#", 0xF183, false},
  {"C.$", 0xF183, false},
  {"CA.", 0xF18A, false},
  {"CAS.", 0xF0D3, true},
  {"CH.", 0xF163, false},
  {"CHA.", 0xF0B2, false},
  {"CHAI.", 0xF0B2, false},
  {"CHR.", 0xF163, false},
  {"CL.", 0xF187, false},
  {"CL.#", 0xF187, false},
  {"CL.$", 0xF187, false},
  {"CLE.", 0xF187, false},
  {"CLE.#", 0xF187, false},
  {"CLE.$", 0xF187, false},
  {"CLEA.", 0xF187, false},
  {"CLEA.#", 0xF187, false},
  {"CLEA.$", 0xF187, false},
  {"CLO.", 0xF089, false},
  {"CLOA.", 0xF089, false},
  {"CO.", 0xF183, false},
  {"CO.#", 0xF183, false},
  {"CO.$", 0xF183, false},
  {"COL.", 0xF0B5, false},
  {"COLO.", 0xF0B5, false},
  {"CON.", 0xF183, false},
  {"CON.#", 0xF183, false},
  {"CON.$", 0xF183, false},
  {"CONS.", 0xF0B1, true},
  {"CONS.#", 0xF0B1, true},
  {"CONS.$", 0xF0B1, true},
  {"CONSO.", 0xF0B1, true},
  {"CONSO.#", 0xF0B1, true},
  {"CONSO.$", 0xF0B1, true},
  {"CONSOL.", 0xF0B1, true},
  {"CONSOL.#", 0xF0B1, true},
  {"CONSOL.$", 0xF0B1, true},
  {"COP.", 0xF0A3, true},
  {"CS.", 0xF095, false},
  {"CS.#", 0xF095, false},
  {"CS.$", 0xF095, false},
  {"CSA.", 0xF095, false},
  {"CSA.#", 0xF095, false},
  {"CSA.$", 0xF095, false},
  {"CSAV.", 0xF095, false},
  {"CSAV.#", 0xF095, false},
  {"CSAV.$", 0xF095, false},
  {"CSI.", 0xE680, false},
  {"CU.", 0xF084, false},
  {"CU.#", 0xF084, false},
  {"CU.$", 0xF084, false},
  {"CUR.", 0xF084, false},
  {"CUR.#", 0xF084, false},
  {"CUR.$", 0xF084, false},
  {"CURS.", 0xF084, false},
  {"CURS.#", 0xF084, false},
  {"CURS.$", 0xF084, false},
  {"CURSO.", 0xF084, false},
  {"CURSO.#", 0xF084, false},
  {"CURSO.$", 0xF084, false},
  {"D.", 0xF18B, false},
  {"DA.", 0xF18D, false},
  {"DAT.", 0xF18D, false},
  {"DE.", 0xF18C, false},
  {"DE.#", 0xF18C, false},
  {"DE.$", 0xF18C, false},
  {"DEG.", 0xF18C, false},
  {"DEG.#", 0xF18C, false},
  {"DEG.$", 0xF18C, false},
  {"DEGR.", 0xF18C, false},
  {"DEGR.#", 0xF18C, false},
  {"DEGR.$", 0xF18C, false},
  {"DEGRE.", 0xF18C, false},
  {"DEGRE.#", 0xF18C, false},
  {"DEGRE.$", 0xF18C, false},
  {"DEL.", 0xF0C2, true},
  {"DEL.#", 0xF0C2, true},
  {"DEL.$", 0xF0C2, true},
  {"DELE.", 0xF0C2, true},
  {"DELE.#", 0xF0C2, true},
  {"DELE.$", 0xF0C2, true},
  {"DELET.", 0xF0C2, true},
  {"DELET.#", 0xF0C2, true},
  {"DELET.$", 0xF0C2, true},
  {"DI.", 0xF18B, false},
  {"DM.", 0xF166, false},
  {"E.", 0xF18E, false},
  {"EL.", 0xF0CF, true},
  {"EN.", 0xF18E, false},
  {"ENDI.", 0xF0CD, true},
  {"ER.", 0xF0C3, true},
  {"ER.#", 0xF0C3, true},
  {"ER.$", 0xF0C3, true},
  {"ERA.", 0xF0C3, true},
  {"ERA.#", 0xF0C3, true},
  {"ERA.$", 0xF0C3, true},
  {"ERAS.", 0xF0C3, true},
  {"ERAS.#", 0xF0C3, true},
  {"ERAS.$", 0xF0C3, true},
  {"ERR.", 0xF1B4, false},
  {"EX.", 0xF178, false},
  {"F.", 0xF1A5, false},
  {"FO.", 0xF1A5, false},
  {"FR.", 0xE250, true},
  {"G.", 0xF192, false},
  {"G.#", 0xF192, false},
  {"G.$", 0xF192, false},
  {"GC.", 0xF093, false},
  {"GC.#", 0xF093, false},
  {"GC.$", 0xF093, false},
  {"GCU.", 0xF093, false},
  {"GCU.#", 0xF093, false},
  {"GCU.$", 0xF093, false},
  {"GCUR.", 0xF093, false},
  {"GCUR.#", 0xF093, false},
  {"GCUR.$", 0xF093, false},
  {"GCURS.", 0xF093, false},
  {"GCURS.#", 0xF093, false},
  {"GCURS.$", 0xF093, false},
  {"GCURSO.", 0xF093, false},
  {"GCURSO.#", 0xF093, false},
  {"GCURSO.$", 0xF093, false},
  {"GL.", 0xE682, false},
  {"GL.#", 0xE682, false},
  {"GL.$", 0xE682, false},
  {"GLC.", 0xE682, false},
  {"GLC.#", 0xE682, false},
  {"GLC.$", 0xE682, false},
  {"GLCU.", 0xE682, false},
  {"GLCU.#", 0xE682, false},
  {"GLCU.$", 0xE682, false},
  {"GLCUR.", 0xE682, false},
  {"GLCUR.#", 0xE682, false},
  {"GLCUR.$", 0xE682, false},
  {"GLCURS.", 0xE682, false},
  {"GLCURS.#", 0xE682, false},
  {"GLCURS.$", 0xE682, false},
  {"GLCURSO.", 0xE682, false},
  {"GLCURSO.#", 0xE682, false},
  {"GLCURSO.$", 0xE682, false},
  {"GO.", 0xF192, false},
  {"GO.#", 0xF192, false},
  {"GO.$", 0xF192, false},
  {"GOS.", 0xF194, false},
  {"GOSU.", 0xF194, false},
  {"GOT.", 0xF192, false},
  {"GOT.#", 0xF192, false},
  {"GOT.$", 0xF192, false},
  {"GP.", 0xF09F, false},
  {"GP.#", 0xF09F, false},
  {"GP.$", 0xF09F, false},
  {"GPR.", 0xF09F, false},
  {"GPR.#", 0xF09F, false},
  {"GPR.$", 0xF09F, false},
  {"GPRI.", 0xF09F, false},
  {"GPRI.#", 0xF09F, false},
  {"GPRI.$", 0xF09F, false},
  {"GPRIN.", 0xF09F, false},
  {"GPRIN.#", 0xF09F, false},
  {"GPRIN.$", 0xF09F, false},
  {"GR.", 0xF186, false},
  {"GRA.", 0xF186, false},
  {"GRAP.", 0xE681, false},
  {"H.#", 0xF071, true},
  {"H.$", 0xF071, true},
  {"HE.#", 0xF071, true},
  {"HE.$", 0xF071, true},
  {"HEX.", 0xF071, true},
  {"HEX.#", 0xF071, true},
  {"HEX.$", 0xF071, true},
  {"I.", 0xF091, false},
  {"I.#", 0xF091, false},
  {"I.$", 0xF091, false},
  {"IN.", 0xF091, false},
  {"IN.#", 0xF091, false},
  {"IN.$", 0xF091, false},
  {"INI.", 0xE390, true},
  {"INK.", 0xF15C, false},
  {"INK.#", 0xF15C, false},
  {"INK.$", 0xF15C, false},
  {"INKE.", 0xF15C, false},
  {"INKE.#", 0xF15C, false},
  {"INKE.$", 0xF15C, false},
  {"INKEY.", 0xF15C, false},
  {"INKEY.#", 0xF15C, false},
  {"INKEY.$", 0xF15C, false},
  {"INP.", 0xF091, false},
  {"INP.#", 0xF091, false},
  {"INP.$", 0xF091, false},
  {"INPU.", 0xF091, false},
  {"INPU.#", 0xF091, false},
  {"INPU.$", 0xF091, false},
  {"KE.", 0xF0E2, true},
  {"L.", 0xF090, false},
  {"L.#", 0xF090, false},
  {"L.$", 0xF090, false},
  {"LE.", 0xF198, false},
  {"LEF.", 0xF17A, false},
  {"LI.", 0xF090, false},
  {"LI.#", 0xF090, false},
  {"LI.$", 0xF090, false},
  {"LIN.", 0xF0B7, false},
  {"LIS.", 0xF090, false},
  {"LIS.#", 0xF090, false},
  {"LIS.$", 0xF090, false},
  {"LL.", 0xF0B8, false},
  {"LL.#", 0xF0B8, false},
  {"LL.$", 0xF0B8, false},
  {"LLI.", 0xF0B8, false},
  {"LLI.#", 0xF0B8, false},
  {"LLI.$", 0xF0B8, false},
  {"LLIS.", 0xF0B8, false},
  {"LLIS.#", 0xF0B8, false},
  {"LLIS.$", 0xF0B8, false},
  {"LP.", 0xF0B9, false},
  {"LP.#", 0xF0B9, false},
  {"LP.$", 0xF0B9, false},
  {"LPR.", 0xF0B9, false},
  {"LPR.#", 0xF0B9, false},
  {"LPR.$", 0xF0B9, false},
  {"LPRI.", 0xF0B9, false},
  {"LPRI.#", 0xF0B9, false},
  {"LPRI.$", 0xF0B9, false},
  {"LPRIN.", 0xF0B9, false},
  {"LPRIN.#", 0xF0B9, false},
  {"LPRIN.$", 0xF0B9, false},
  {"M.", 0xF158, false},
  {"ME.", 0xF158, false},
  {"MER.", 0xF08F, false},
  {"MERG.", 0xF08F, false},
  {"MI.", 0xF17B, false},
  {"MI.#", 0xF17B, false},
  {"MI.$", 0xF17B, false},
  {"MID.", 0xF17B, false},
  {"MID.#", 0xF17B, false},
  {"MID.$", 0xF17B, false},
  {"N.", 0xF19A, false},
  {"N.#", 0xF19A, false},
  {"N.$", 0xF19A, false},
  {"NE.", 0xF19A, false},
  {"NE.#", 0xF19A, false},
  {"NE.$", 0xF19A, false},
  {"NEX.", 0xF19A, false},
  {"NEX.#", 0xF19A, false},
  {"NEX.$", 0xF19A, false},
  {"NO.", 0xF16D, false},
  {"O.", 0xF19C, false},
  {"P.", 0xF097, false},
  {"P.#", 0xF097, false},
  {"P.$", 0xF097, false},
  {"PAU.", 0xF1A2, false},
  {"PAUS.", 0xF1A2, false},
  {"PE.", 0xF16F, false},
  {"POI.", 0xF168, false},
  {"POK.", 0xF1A1, false},
  {"PR.", 0xF097, false},
  {"PR.#", 0xF097, false},
  {"PR.$", 0xF097, false},
  {"PRI.", 0xF097, false},
  {"PRI.#", 0xF097, false},
  {"PRI.$", 0xF097, false},
  {"PRIN.", 0xF097, false},
  {"PRIN.#", 0xF097, false},
  {"PRIN.$", 0xF097, false},
  {"R.", 0xF1A4, false},
  {"RA.", 0xF1A8, false},
  {"RA.#", 0xF1A8, false},
  {"RA.$", 0xF1A8, false},
  {"RAD.", 0xF1AA, false},
  {"RAD.#", 0xF1AA, false},
  {"RAD.$", 0xF1AA, false},
  {"RADI.", 0xF1AA, false},
  {"RADI.#", 0xF1AA, false},
  {"RADI.$", 0xF1AA, false},
  {"RADIA.", 0xF1AA, false},
  {"RADIA.#", 0xF1AA, false},
  {"RADIA.$", 0xF1AA, false},
  {"RAN.", 0xF1A8, false},
  {"RAN.#", 0xF1A8, false},
  {"RAN.$", 0xF1A8, false},
  {"RAND.", 0xF1A8, false},
  {"RAND.#", 0xF1A8, false},
  {"RAND.$", 0xF1A8, false},
  {"RANDO.", 0xF1A8, false},
  {"RANDO.#", 0xF1A8, false},
  {"RANDO.$", 0xF1A8, false},
  {"RE.", 0xF199, false},
  {"RE.#", 0xF199, false},
  {"RE.$", 0xF199, false},
  {"REA.", 0xF1A6, false},
  {"REN.", 0xF0C8, true},
  {"REP.", 0xE383, true},
  {"REP.#", 0xE383, true},
  {"REP.$", 0xE383, true},
  {"REPE.", 0xE383, true},
  {"REPE.#", 0xE383, true},
  {"REPE.$", 0xE383, true},
  {"REPEA.", 0xE383, true},
  {"REPEA.#", 0xE383, true},
  {"REPEA.$", 0xE383, true},
  {"RES.", 0xF1A7, false},
  {"RES.#", 0xF1A7, false},
  {"RES.$", 0xF1A7, false},
  {"REST.", 0xF1A7, false},
  {"REST.#", 0xF1A7, false},
  {"REST.$", 0xF1A7, false},
  {"RESTO.", 0xF1A7, false},
  {"RESTO.#", 0xF1A7, false},
  {"RESTO.$", 0xF1A7, false},
  {"RESTOR.", 0xF1A7, false},
  {"RESTOR.#", 0xF1A7, false},
  {"RESTOR.$", 0xF1A7, false},
  {"RESU.", 0xE2C3, true},
  {"RET.", 0xF199, false},
  {"RET.#", 0xF199, false},
  {"RET.$", 0xF199, false},
  {"RETU.", 0xF199, false},
  {"RETU.#", 0xF199, false},
  {"RETU.$", 0xF199, false},
  {"RETUR.", 0xF199, false},
  {"RETUR.#", 0xF199, false},
  {"RETUR.$", 0xF199, false},
  {"RI.", 0xF172, false},
  {"RI.#", 0xF172, false},
  {"RI.$", 0xF172, false},
  {"RIG.", 0xF172, false},
  {"RIG.#", 0xF172, false},
  {"RIG.$", 0xF172, false},
  {"RIGH.", 0xF172, false},
  {"RIGH.#", 0xF172, false},
  {"RIGH.$", 0xF172, false},
  {"RIGHT.", 0xF172, false},
  {"RIGHT.#", 0xF172, false},
  {"RIGHT.$", 0xF172, false},
  {"RL.", 0xF0BA, false},
  {"RL.#", 0xF0BA, false},
  {"RL.$", 0xF0BA, false},
  {"RLI.", 0xF0BA, false},
  {"RLI.#", 0xF0BA, false},
  {"RLI.$", 0xF0BA, false},
  {"RLIN.", 0xF0BA, false},
  {"RLIN.#", 0xF0BA, false},
  {"RLIN.$", 0xF0BA, false},
  {"RN.", 0xF17C, false},
  {"RU.", 0xF1A4, false},
  {"S.", 0xF1AC, false},
  {"S.#", 0xF1AC, false},
  {"S.$", 0xF1AC, false},
  {"SG.", 0xF179, false},
  {"SI.", 0xF17D, false},
  {"SO.", 0xE684, false},
  {"SO.#", 0xE684, false},
  {"SO.$", 0xE684, false},
  {"SOR.", 0xE684, false},
  {"SOR.#", 0xE684, false},
  {"SOR.$", 0xE684, false},
  {"SORG.", 0xE684, false},
  {"SORG.#", 0xE684, false},
  {"SORG.$", 0xE684, false},
  {"SQ.", 0xF16B, false},
  {"ST.", 0xF1AC, false},
  {"ST.#", 0xF1AC, false},
  {"ST.$", 0xF1AC, false},
  {"STE.", 0xF1AD, false},
  {"STO.", 0xF1AC, false},
  {"STO.#", 0xF1AC, false},
  {"STO.$", 0xF1AC, false},
  {"STR.", 0xF161, false},
  {"SW.", 0xE380, true},
  {"SW.#", 0xE380, true},
  {"SW.$", 0xE380, true},
  {"SWI.", 0xE380, true},
  {"SWI.#", 0xE380, true},
  {"SWI.$", 0xE380, true},
  {"SWIT.", 0xE380, true},
  {"SWIT.#", 0xE380, true},
  {"SWIT.$", 0xE380, true},
  {"SWITC.", 0xE380, true},
  {"SWITC.#", 0xE380, true},
  {"SWITC.$", 0xE380, true},
  {"T.", 0xF1AE, false},
  {"T.#", 0xF1AE, false},
  {"T.$", 0xF1AE, false},
  {"TA.", 0xF17F, false},
  {"TE.", 0xE686, false},
  {"TH.", 0xF1AE, false},
  {"TH.#", 0xF1AE, false},
  {"TH.$", 0xF1AE, false},
  {"THE.", 0xF1AE, false},
  {"THE.#", 0xF1AE, false},
  {"THE.$", 0xF1AE, false},
  {"TR.", 0xF1AF, false},
  {"TROF.", 0xF1B0, false},
  {"U.", 0xF085, false},
  {"U.#", 0xF085, false},
  {"U.$", 0xF085, false},
  {"UN.", 0xE384, true},
  {"UN.#", 0xE384, true},
  {"UN.$", 0xE384, true},
  {"UNT.", 0xE384, true},
  {"UNT.#", 0xE384, true},
  {"UNT.$", 0xE384, true},
  {"UNTI.", 0xE384, true},
  {"UNTI.#", 0xE384, true},
  {"UNTI.$", 0xE384, true},
  {"US.", 0xF085, false},
  {"US.#", 0xF085, false},
  {"US.$", 0xF085, false},
  {"USI.", 0xF085, false},
  {"USI.#", 0xF085, false},
  {"USI.$", 0xF085, false},
  {"USIN.", 0xF085, false},
  {"USIN.#", 0xF085, false},
  {"USIN.$", 0xF085, false},
  {"V.", 0xF162, false},
  {"W.", 0xF1B3, false},
  {"W.#", 0xF1B3, false},
  {"W.$", 0xF1B3, false},
  {"WA.", 0xF1B3, false},
  {"WA.#", 0xF1B3, false},
  {"WA.$", 0xF1B3, false},
  {"WAI.", 0xF1B3, false},
  {"WAI.#", 0xF1B3, false},
  {"WAI.$", 0xF1B3, false},
  {"WE.", 0xE386, true},
  {"WH.", 0xF0D6, true},
  {"WH.#", 0xF0D6, true},
  {"WH.$", 0xF0D6, true},
  {"WHI.", 0xF0D6, true},
  {"WHI.#", 0xF0D6, true},
  {"WHI.$", 0xF0D6, true},
  {"WHIL.", 0xF0D6, true},
  {"WHIL.#", 0xF0D6, true},
  {"WHIL.$", 0xF0D6, true},
};

static char maiuscolo(char c) {
  return (c >= 'a' && c <= 'z') ? static_cast<char>(c - 'a' + 'A') : c;
}

static bool spazio(char c) { return c == ' ' || c == '\t'; }

// Per CLOADa/r, CSAVEa/r e MERGEa della CE-158 va conservata la minuscola.
static char carattereComando(const char *inizio, const char *p) {
  if (*p == 'a' || *p == 'r') {
    const char *fine = p;
    if (fine > inizio && spazio(fine[-1])) --fine;
    if (fine - inizio >= 5) {
      const char *q = fine - 5;
      char parola[6];
      for (size_t i = 0; i < 5; ++i) parola[i] = maiuscolo(q[i]);
      parola[5] = '\0';
      if (strcmp(parola, "CLOAD") == 0 || strcmp(parola, "CSAVE") == 0 ||
          (*p == 'a' && strcmp(parola, "MERGE") == 0)) return *p;
    }
  }
  return maiuscolo(*p);
}

// Come IsChar4Cmd del sorgente: il token non attraversa spazi o punteggiatura.
static size_t lunghezzaParola(const char *p, const char *fine,
                             const char *inizio, bool abbreviazioni) {
  size_t n = 0;
  while (p + n < fine) {
    const char c = carattereComando(inizio, p + n);
    if (c >= 'A' && c <= 'Z') { ++n; continue; }
    if ((c == '$' || c == '#') && n > 1) { ++n; break; }
    if (c == '.' && n > 0 && abbreviazioni) {
      ++n;
      if (p + n < fine && p[n] == '$') ++n;
      break;
    }
    break;
  }
  return n;
}

static const Token *cerca(const Token *tabella, size_t quanti, const char *p,
                          size_t disponibili, const char *inizio,
                          bool estensioni, size_t &consumati) {
  const Token *migliore = nullptr;
  for (size_t i = 0; i < quanti; ++i) {
    const Token &t = tabella[i];
    if (t.estensione && !estensioni) continue;
    const size_t n = strlen(t.testo);
    if (n > disponibili || n <= consumati) continue;
    size_t j = 0;
    while (j < n && carattereComando(inizio, p + j) == t.testo[j]) ++j;
    if (j == n) { migliore = &t; consumati = n; }
  }
  return migliore;
}

static const Token *trovaToken(const char *p, const char *fine,
                               const char *inizio, const Opzioni &opzioni,
                               size_t &consumati) {
  const size_t parola = lunghezzaParola(p, fine, inizio, opzioni.abbreviazioni);
  consumati = 0;
  if (parola == 0) return nullptr;
  const Token *t = cerca(token, sizeof(token) / sizeof(token[0]), p, parola,
                         inizio, opzioni.estensioni, consumati);
  if (opzioni.abbreviazioni) {
    const Token *a = cerca(alias, sizeof(alias) / sizeof(alias[0]), p, parola,
                           inizio, opzioni.estensioni, consumati);
    if (a) t = a;
  }
  return t;
}

// Il corpo ha un campo lunghezza di un byte, incluso il CR finale.
static bool aggiungi(uint8_t *corpo, size_t &n, uint8_t c) {
  if (n >= 254) return false;
  corpo[n++] = c;
  return true;
}

} // namespace

Risultato creaImmagine(const char *bas, uint8_t *img, size_t capacita,
                      const Opzioni &opzioni) {
  Risultato r;
  const auto errore = [&](Errore e) -> Risultato {
    r.errore = e;
    r.lunghezza = 0;
    return r;
  };
  if (!bas || (!img && capacita)) return errore(Errore::ArgomentoNonValido);
  const char *p = bas;
  // Un eventuale BOM UTF-8 iniziale non fa parte del programma.
  if (strlen(p) >= 3 && static_cast<uint8_t>(p[0]) == 0xEF &&
      static_cast<uint8_t>(p[1]) == 0xBB &&
      static_cast<uint8_t>(p[2]) == 0xBF) p += 3;
  uint16_t precedente = 0;

  while (*p) {
    ++r.rigaTesto;
    r.numeroRiga = 0;
    r.colonna = 1;
    const char *inizio = p;
    const char *fine = p;
    while (*fine && *fine != '\r' && *fine != '\n') ++fine;
    const char *prossima = fine;
    if (*prossima == '\r') ++prossima;
    if (*prossima == '\n') ++prossima;
    // Come bas2img, ignora il bianco finale anche nei commenti.
    while (fine > inizio && spazio(fine[-1])) --fine;
    while (p < fine && spazio(*p)) ++p;
    if (p == fine) { p = prossima; continue; }
    r.colonna = static_cast<size_t>(p - inizio) + 1;
    if (*p < '0' || *p > '9') return errore(Errore::NumeroRigaMancante);
    uint32_t numero = 0;
    while (p < fine && *p >= '0' && *p <= '9') {
      numero = numero * 10 + static_cast<uint8_t>(*p++ - '0');
      if (numero > 65279) return errore(Errore::NumeroRigaNonValido);
    }
    if (numero == 0) return errore(Errore::NumeroRigaNonValido);
    r.numeroRiga = static_cast<uint16_t>(numero);
    if (numero <= precedente) return errore(Errore::RigheNonCrescenti);
    while (p < fine && spazio(*p)) ++p;
    if (p < fine && *p == ':') ++p; // Accetta anche listati nella forma 10:PRINT.
    while (p < fine && spazio(*p)) ++p;
    if (p == fine) return errore(Errore::IstruzioneMancante);

    uint8_t corpo[255];
    size_t n = 0;
    bool inStringa = false;
    bool commento = false;
    while (p < fine) {
      r.colonna = static_cast<size_t>(p - inizio) + 1;
      const uint8_t c = static_cast<uint8_t>(*p);
      if ((c < 32 && c != '\t') || c > 126)
        return errore(Errore::CarattereNonSupportato);
      if (commento) {
        if (!aggiungi(corpo, n, c)) return errore(Errore::RigaTroppoLunga);
        ++p;
      } else if (*p == '"') {
        if (!aggiungi(corpo, n, '"')) return errore(Errore::RigaTroppoLunga);
        inStringa = !inStringa;
        ++p;
      } else if (inStringa) {
        if (!aggiungi(corpo, n, c)) return errore(Errore::RigaTroppoLunga);
        ++p;
      } else if (spazio(*p)) {
        ++p; // Il PC-1500 non conserva gli spazi tra gli elementi del BASIC.
      } else if (*p == '\'') {
        if (!aggiungi(corpo, n, 0xF1) || !aggiungi(corpo, n, 0xAB))
          return errore(Errore::RigaTroppoLunga);
        ++p;
        commento = true;
      } else {
        size_t consumati = 0;
        const Token *t = trovaToken(p, fine, inizio, opzioni, consumati);
        if (t) {
          if (!aggiungi(corpo, n, static_cast<uint8_t>(t->codice >> 8)) ||
              !aggiungi(corpo, n, static_cast<uint8_t>(t->codice)))
            return errore(Errore::RigaTroppoLunga);
          p += consumati;
          if (t->codice == 0xF1AB) {
            commento = true;
            while (p < fine && spazio(*p)) ++p;
          }
        } else {
          if (!aggiungi(corpo, n, static_cast<uint8_t>(carattereComando(inizio, p))))
            return errore(Errore::RigaTroppoLunga);
          ++p;
        }
      }
    }
    if (inStringa && !commento) return errore(Errore::StringaNonChiusa);
    corpo[n++] = 0x0D;
    const size_t totale = r.lunghezza + 3 + n;
    if (totale > 65535) return errore(Errore::ProgrammaTroppoGrande);
    if (img) {
      if (totale > capacita) return errore(Errore::BufferInsufficiente);
      img[r.lunghezza++] = static_cast<uint8_t>(numero >> 8);
      img[r.lunghezza++] = static_cast<uint8_t>(numero);
      img[r.lunghezza++] = static_cast<uint8_t>(n);
      memcpy(img + r.lunghezza, corpo, n);
    } else {
      r.lunghezza += 3;
    }
    r.lunghezza += n;
    precedente = static_cast<uint16_t>(numero);
    ++r.righe;
    p = prossima;
  }
  if (!r.righe) return errore(Errore::ProgrammaVuoto);
  r.rigaTesto = 0;
  r.numeroRiga = 0;
  r.colonna = 0;
  return r;
}

Risultato misuraImmagine(const char *bas, const Opzioni &opzioni) {
  return creaImmagine(bas, nullptr, 0, opzioni);
}

const char *descriviErrore(Errore e) {
  switch (e) {
    case Errore::Nessuno: return "Nessun errore";
    case Errore::ArgomentoNonValido: return "Argomento non valido";
    case Errore::ProgrammaVuoto: return "Programma vuoto";
    case Errore::NumeroRigaMancante: return "Numero di riga mancante";
    case Errore::NumeroRigaNonValido: return "Numero di riga fuori intervallo 1..65279";
    case Errore::RigheNonCrescenti: return "Numeri di riga duplicati o non crescenti";
    case Errore::IstruzioneMancante: return "Riga numerata senza istruzioni";
    case Errore::CarattereNonSupportato: return "Carattere non ASCII: usare testo ASCII";
    case Errore::StringaNonChiusa: return "Stringa senza virgolette di chiusura";
    case Errore::RigaTroppoLunga: return "Corpo tokenizzato della riga oltre 255 byte";
    case Errore::BufferInsufficiente: return "Buffer IMG insufficiente";
    case Errore::ProgrammaTroppoGrande: return "IMG oltre 65535 byte";
  }
  return "Errore sconosciuto";
}

} // namespace SharpBasic1500
