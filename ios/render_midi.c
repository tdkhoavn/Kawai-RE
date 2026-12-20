// Runs on the Mac: plays a MIDI file through the synthesizer of macOS into a
// WAV file, because iOS has no instruments for MIDI.
//   clang ios/render_midi.c -o render_midi -framework AudioToolbox -framework CoreFoundation
//   render_midi <song.mid> <instruments.dls or .sf2> <out.wav>
// The gm.dls of Windows has to go through ios/strip_dls.py first.
#include <AudioToolbox/AudioToolbox.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define RATE 44100.0
#define FRAMES 512
#define TAIL 2.5  // seconds for the last notes to fade

static void check(OSStatus status, const char* what) {
    if (status == noErr) return;
    fprintf(stderr, "%s: %d\n", what, (int)status);
    exit(1);
}

static CFURLRef url(const char* path) {
    return CFURLCreateFromFileSystemRepresentation(NULL, (const UInt8*)path, (CFIndex)strlen(path), false);
}

int main(int argc, char** argv) {
    if (argc != 4) return 2;
    AUGraph graph;
    AUNode synthNode, outputNode;
    AudioUnit synth, output;
    const AudioComponentDescription synthKind = {kAudioUnitType_MusicDevice, kAudioUnitSubType_DLSSynth,
                                                 kAudioUnitManufacturer_Apple, 0, 0};
    const AudioComponentDescription outputKind = {kAudioUnitType_Output, kAudioUnitSubType_GenericOutput,
                                                  kAudioUnitManufacturer_Apple, 0, 0};
    check(NewAUGraph(&graph), "graph");
    check(AUGraphAddNode(graph, &synthKind, &synthNode), "synthesizer");
    check(AUGraphAddNode(graph, &outputKind, &outputNode), "output");
    check(AUGraphConnectNodeInput(graph, synthNode, 0, outputNode, 0), "connection");
    check(AUGraphOpen(graph), "open");
    check(AUGraphNodeInfo(graph, synthNode, NULL, &synth), "synthesizer unit");
    check(AUGraphNodeInfo(graph, outputNode, NULL, &output), "output unit");

    AudioStreamBasicDescription format = {RATE, kAudioFormatLinearPCM, kAudioFormatFlagsNativeFloatPacked, 8, 1, 8, 2, 32, 0};
    check(AudioUnitSetProperty(output, kAudioUnitProperty_StreamFormat, kAudioUnitScope_Output, 0, &format, sizeof format),
          "format");
    const CFURLRef bank = url(argv[2]);
    check(AudioUnitSetProperty(synth, kMusicDeviceProperty_SoundBankURL, kAudioUnitScope_Global, 0, &bank, sizeof bank),
          "instruments");
    const UInt32 offline = 1;
    check(AudioUnitSetProperty(synth, kAudioUnitProperty_OfflineRender, kAudioUnitScope_Global, 0, &offline, sizeof offline),
          "offline");
    check(AUGraphInitialize(graph), "initialize");

    MusicSequence song;
    MusicPlayer player;
    check(NewMusicSequence(&song), "sequence");
    check(MusicSequenceFileLoad(song, url(argv[1]), kMusicSequenceFile_MIDIType, 0), argv[1]);
    check(MusicSequenceSetAUGraph(song, graph), "sequence graph");
    UInt32 tracks = 0;
    MusicTimeStamp beats = 0;
    check(MusicSequenceGetTrackCount(song, &tracks), "tracks");
    for (UInt32 i = 0; i < tracks; ++i) {
        MusicTrack track;
        MusicTimeStamp length = 0;
        UInt32 size = sizeof length;
        check(MusicSequenceGetIndTrack(song, i, &track), "track");
        check(MusicTrackGetProperty(track, kSequenceTrackProperty_TrackLength, &length, &size), "length");
        if (length > beats) beats = length;
    }
    Float64 seconds = 0;
    check(MusicSequenceGetSecondsForBeats(song, beats, &seconds), "duration");
    check(NewMusicPlayer(&player), "player");
    check(MusicPlayerSetSequence(player, song), "player sequence");
    check(MusicPlayerPreroll(player), "preroll");
    check(MusicPlayerStart(player), "start");

    const size_t total = (size_t)((seconds + TAIL) * RATE);
    float* samples = calloc(total + FRAMES, 8);
    AudioTimeStamp time = {0};
    time.mFlags = kAudioTimeStampSampleTimeValid;
    for (size_t at = 0; at < total; at += FRAMES) {
        AudioBufferList buffers = {1, {{2, FRAMES * 8, samples + at * 2}}};
        AudioUnitRenderActionFlags flags = 0;
        check(AudioUnitRender(output, &flags, &time, 0, FRAMES, &buffers), "render");
        time.mSampleTime += FRAMES;
    }

    double peak = 0, sum = 0;
    for (size_t i = 0; i < total * 2; ++i) {
        peak = fmax(peak, fabs(samples[i]));
        sum += samples[i] * samples[i];
    }
    printf("%s: %.1f s, peak %.3f, rms %.4f\n", argv[1], seconds + TAIL, peak, sqrt(sum / (double)(total * 2)));
    if (peak == 0) return 1;
    AudioStreamBasicDescription stored = {RATE, kAudioFormatLinearPCM,
                                          kAudioFormatFlagIsSignedInteger | kAudioFormatFlagIsPacked, 4, 1, 4, 2, 16, 0};
    ExtAudioFileRef file;
    check(ExtAudioFileCreateWithURL(url(argv[3]), kAudioFileWAVEType, &stored, NULL, kAudioFileFlags_EraseFile, &file), argv[3]);
    check(ExtAudioFileSetProperty(file, kExtAudioFileProperty_ClientDataFormat, sizeof format, &format), "file format");
    for (size_t i = 0; i < total * 2; ++i) samples[i] = (float)(samples[i] * 0.7 / peak);  // leaves room for the effects
    for (size_t at = 0; at < total; at += 1 << 15) {
        const UInt32 count = (UInt32)(total - at < 1 << 15 ? total - at : 1 << 15);
        AudioBufferList buffers = {1, {{2, count * 8, samples + at * 2}}};
        check(ExtAudioFileWrite(file, count, &buffers), "write");
    }
    check(ExtAudioFileDispose(file), "close");
    return 0;
}
