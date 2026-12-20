#include "app/ios.h"

#import <AVFoundation/AVFoundation.h>

namespace kawai {

bool otherAudioPlaying() { return [AVAudioSession sharedInstance].otherAudioPlaying; }

}  // namespace kawai
