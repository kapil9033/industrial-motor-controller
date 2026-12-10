#include "application/adc_diagnostic_statistics.hpp"
#include <cstdlib>
void check(bool value){if(!value)std::exit(EXIT_FAILURE);}
int main(){
    app::AdcDiagnosticStatistics s{};
    app::RawCurrentFrame r{{2160,5,2148},100,true,false};
    s.add(r);check(s.count==1 && s.minimum[1]==5 && s.maximum[0]==2160);
    r.timestamp_us=500;r.code={2150,6,2150};s.add(r);
    check(s.count==2 && s.minimum[0]==2150 && s.maximum[1]==6 &&
          s.max_frame_interval_us==400);
    r.valid=false;s.add(r);check(s.count==2 && !s.timing_invalid);
    r.valid=true;s.add(r);check(s.timing_invalid && s.count==2);
    r.timestamp_us=900;s.add(r);check(s.count==2);
    app::AdcDiagnosticStatistics t{};r.timestamp_us=0;t.add(r);
    r.timestamp_us=static_cast<std::uint64_t>(UINT32_MAX)+1;t.add(r);
    check(t.max_frame_interval_us==UINT32_MAX);
}
