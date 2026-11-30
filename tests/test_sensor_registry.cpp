#include "sensor_registry.hpp"
#include <cstdlib>
#include <iostream>
#include <limits>
using namespace app::simulation;
namespace {
void check(bool v,const char* m) { if (!v) { std::cerr<<m<<'\n'; std::exit(EXIT_FAILURE); } }
}
int main() {
    SensorRegistry r;
    check(r.evaluate(0)==SensorResult::Missing,"empty");
    check(r.add({0,SensorKind::Lidar,1,SensorUnit::Metres,10,1})==SensorResult::InvalidConfig,"zero source");
    check(r.add({1,SensorKind::Lidar,1,SensorUnit::Metres,10,1})==SensorResult::Ok,"lidar");
    check(r.add({1,SensorKind::Camera,2,SensorUnit::Metres,10,1})==SensorResult::Duplicate,"duplicate");
    check(r.add({2,SensorKind::Legacy,1,SensorUnit::Boolean,10,0})==SensorResult::Ok,"legacy");
    check(r.seal()==SensorResult::Ok,"seal");
    check(r.evaluate(0)==SensorResult::Missing,"missing");
    SensorObservation a{1,SensorKind::Lidar,1,SensorUnit::Metres,1,0,2,true};
    SensorObservation b{2,SensorKind::Legacy,1,SensorUnit::Boolean,1,0,1,true};
    check(r.ingest(a,0)==SensorResult::Ok && r.ingest(b,0)==SensorResult::Ok,"valid");
    check(r.evaluate(9)==SensorResult::Ok,"fresh");
    check(r.evaluate(10)==SensorResult::Expired,"boundary");
    a.tick=10; a.sequence=2; a.frame=9;
    check(r.ingest(a,10)==SensorResult::MetadataMismatch,"frame");
    check(r.evaluate(10)==SensorResult::InvalidValue,"invalidated");
    a.frame=1; a.value=std::numeric_limits<float>::quiet_NaN();
    check(r.ingest(a,10)==SensorResult::InvalidValue,"nan");
    a.value=2;
    check(r.ingest(a,10)==SensorResult::Ok,"new sample");
    check(r.ingest(a,10)==SensorResult::Replay,"replay");
    a.sequence=3; a.value=0.5F;
    check(r.ingest(a,10)==SensorResult::Ok,"near");
    b.sequence=2; b.tick=10;
    check(r.ingest(b,10)==SensorResult::Ok,"renew");
    check(r.evaluate(10)==SensorResult::Blocked,"blocked");
    check(r.evaluate(9)==SensorResult::InvalidTime,"rollback");
    check(r.evaluate(11)==SensorResult::InvalidTime,"sticky clock");
    std::cout<<"PASS: sensor contracts\n";
}
