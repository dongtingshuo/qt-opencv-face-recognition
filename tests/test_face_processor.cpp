#include "face_processor.h"

#include <cassert>
#include <string>

int main()
{
    assert(FaceProcessor::isValidPersonName("Alice Smith"));
    assert(FaceProcessor::isValidPersonName("person_01"));
    assert(FaceProcessor::isValidPersonName(u8"测试用户"));

    assert(!FaceProcessor::isValidPersonName(""));
    assert(!FaceProcessor::isValidPersonName("."));
    assert(!FaceProcessor::isValidPersonName(".."));
    assert(!FaceProcessor::isValidPersonName("../escape"));
    assert(!FaceProcessor::isValidPersonName("nested/name"));
    assert(!FaceProcessor::isValidPersonName("bad:name"));
    assert(!FaceProcessor::isValidPersonName("trailing."));
    assert(!FaceProcessor::isValidPersonName("trailing "));
    assert(!FaceProcessor::isValidPersonName("CON"));
    assert(!FaceProcessor::isValidPersonName("lpt1.txt"));
    assert(!FaceProcessor::isValidPersonName(std::string("control") + '\n'));
    return 0;
}
