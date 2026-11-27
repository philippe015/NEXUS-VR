#include "../Source/NexusVR/NexusHostPolicy.h"
#include <cassert>
#include <limits>
int main()
{
    using namespace NexusHostPolicy;
    const Sample good{11.0,4.0};
    const Sample busy{24.0,4.0};
    const Sample low{11.0,0.5};
    assert(Ready(good));
    assert(!Ready(Sample{}));
    assert(Score(good,0,false)==100);
    assert(Score(good,10,false)>Score(good,70,false));
    assert(Score(good,10,false)>Score(Sample{16.0,4.0},10,false));
    assert(Score(good,10,false)>Score(Sample{11.0,2.0},10,false));
    assert(Score(good,10,true)==-1);
    assert(Score(good,9999,false)==-1);
    assert(Score(Sample{},10,false)==-1);
    assert(Score(Sample{std::numeric_limits<double>::quiet_NaN(),4},10,false)==-1);
    assert(UpdateBlocked(busy,false));
    assert(UpdateBlocked(low,false));
    assert(!UpdateBlocked(good,false));
    assert(UpdateBlocked(Sample{18,3},true));
    assert(!UpdateBlocked(Sample{16,3},true));
    assert(UpdateBlocked(Sample{},true));
    assert(!UpdateBlocked(Sample{},false));
}
