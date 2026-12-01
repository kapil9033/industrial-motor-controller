#include "application/bench_control.hpp"
#include <cstdlib>
#include <iostream>
using namespace app::bench;
void check(bool value) { if (!value) std::exit(EXIT_FAILURE); }
int main()
{
    // Synthetic fixture values only; not motor commissioning settings.
    const Config config{100,200,10,5};
    Controller c(config);
    Feedback f{true,false,false,20,1};
    check(c.update(500,f,1).planned_permille==10);
    check(c.update(500,f,1).planned_permille==10);
    f.sample_tick=2;
    check(c.update(500,f,2).planned_permille==20);
    check(c.status().requested_permille==100);
    check(c.update(0,f,2).planned_permille==0);
    f.hardware_trip=true;
    check(c.update(50,f,2).fault==Fault::HardwareTrip);
    f.hardware_trip=false;
    check(c.update(50,f,3).planned_permille==0);
    Controller current(config);
    f.absolute_current_ma=200;
    check(current.update(50,f,3).fault==Fault::Overcurrent);
    Controller thermal(config);
    f.absolute_current_ma=20; f.thermal_trip=true;
    check(thermal.update(50,f,3).fault==Fault::ThermalTrip);
    Controller stale(config);
    f.thermal_trip=false;
    check(stale.update(50,f,7).fault==Fault::StaleFeedback);
    Controller invalid(config);
    f.valid=false;
    check(invalid.update(50,f,3).fault==Fault::InvalidFeedback);
    Controller clock(config);
    f.valid=true;
    clock.update(50,f,3);
    check(clock.update(50,f,2).fault==Fault::ClockRegression);
    Controller defaults(Config{});
    check(defaults.status().fault==Fault::InvalidConfig);
    static_assert(!Status::physical_output_authorized);
    std::cout<<"PASS: bench demand planning\n";
}
