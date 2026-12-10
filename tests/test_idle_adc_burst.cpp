#include "application/idle_adc_burst.hpp"
#include <cstdlib>
void check(bool b){if(!b)std::exit(EXIT_FAILURE);}
int main(){
    app::IdleAdcBurst s{};
    check(!s.complete() && s.mean_code()==0);
    for(std::uint32_t i=0;i<s.target_count;++i)
        check(s.add(4U+i%3U,0xFFFFFF00U+i*800U));
    check(s.complete() && s.count==1024 && s.minimum==4 && s.maximum==6);
    check(s.min_interval==800 && s.max_interval==800 && s.mean_code()==5);
    check(!s.add(5,0) && s.count==1024);
    app::IdleAdcBurst missed{};
    check(missed.add(0,0));check(missed.add(4095,1600));
    check(missed.add(5,1600));check(missed.interval_errors==2 && !missed.complete());
    app::IdleAdcBurst invalid{};
    check(!invalid.add(4096,0) && invalid.invalid_code);
    check(!invalid.add(5,800) && invalid.count==0);
}
