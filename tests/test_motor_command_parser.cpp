#include "communication/motor_command_parser.hpp"
#include <cstdlib>
using namespace communication;
void check(bool b){if(!b)std::exit(EXIT_FAILURE);}
MotorCommand line(MotorCommandParser& p,const char* s){
    MotorCommand result=MotorCommand::None;
    while(*s){const auto r=p.feed(*s++);if(r!=MotorCommand::None)result=r;}
    return result;
}
int main(){
    MotorCommandParser p;
    check(line(p,"START")==MotorCommand::None);
    check(p.feed('\r')==MotorCommand::Start);
    check(p.feed('\n')==MotorCommand::None);
    check(line(p,"STOP\n")==MotorCommand::Stop);
    check(line(p,"STATUS\r\n")==MotorCommand::Status);
    check(line(p,"STARTX\n")==MotorCommand::Invalid);
    check(line(p,"start\n")==MotorCommand::Invalid);
    check(line(p,"AAAAAAAAAAAAAAAAASTART\n")==MotorCommand::Invalid);
    p.discard_line();
    check(line(p,"START\n")==MotorCommand::Invalid);
    check(line(p,"STOP\n")==MotorCommand::Stop);
}
