#include "SharpBasic1500.h"
#include <fstream>
#include <iostream>
#include <iterator>
#include <vector>
int main(int argc,char**argv){int errors=0;for(int i=1;i<argc;i++){std::ifstream f(argv[i]);std::string s((std::istreambuf_iterator<char>(f)),{});auto r=SharpBasic1500::misuraImmagine(s.c_str());std::vector<uint8_t> v(r.lunghezza);if(r.ok())r=SharpBasic1500::creaImmagine(s.c_str(),v.data(),v.size());std::cout<<argv[i]<<": "<<r.lunghezza<<" byte, "<<r.righe<<" righe, "<<SharpBasic1500::descriviErrore(r.errore)<<" (linea "<<r.numeroRiga<<")\n";errors+=!r.ok();}return !!errors;}
