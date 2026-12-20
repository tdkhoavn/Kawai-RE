// Runs on a jailbroken device with AppSync Unified: installs an .ipa, or opens
// an installed app. Usage: kawai_install <file.ipa> | --open <bundle id>
#import <Foundation/Foundation.h>
#import <objc/runtime.h>

@interface LSApplicationWorkspace : NSObject
+ (instancetype)defaultWorkspace;
- (BOOL)installApplication:(NSURL*)url withOptions:(NSDictionary*)options error:(NSError**)error;
- (BOOL)openApplicationWithBundleID:(NSString*)identifier;
@end

int main(int argc, char** argv) {
    @autoreleasepool {
        LSApplicationWorkspace* workspace = [objc_getClass("LSApplicationWorkspace") defaultWorkspace];
        if (argc == 3 && strcmp(argv[1], "--open") == 0)
            return [workspace openApplicationWithBundleID:@(argv[2])] ? 0 : 1;
        if (argc != 2 || !workspace) return 2;
        NSError* error = nil;
        const BOOL ok = [workspace installApplication:[NSURL fileURLWithPath:@(argv[1])]
                                          withOptions:@{@"CFBundleIdentifier": @"local.kawai"}
                                                error:&error];
        printf("%s\n", ok ? "installed" : error.description.UTF8String);
        return ok ? 0 : 1;
    }
}
