// JPEG decoding on the Mac's video hardware, through VideoToolbox. It also shrinks the picture.
#include <Accelerate/Accelerate.h>
#include <VideoToolbox/VideoToolbox.h>
#include <stdlib.h>

typedef struct {
    VTDecompressionSessionRef session;
    CMVideoFormatDescriptionRef format;
    uint32_t from_w, from_h, to_w, to_h;
} Decoder;

static void drop(Decoder *d) {
    if (d->session) {
        VTDecompressionSessionInvalidate(d->session);
        CFRelease(d->session);
    }
    if (d->format) CFRelease(d->format);
    d->session = NULL;
    d->format = NULL;
}

static void keep(void *unused, void *out, OSStatus status, VTDecodeInfoFlags flags, CVImageBufferRef picture, CMTime at, CMTime lasts) {
    if (status == noErr && picture) *(CVPixelBufferRef *)out = (CVPixelBufferRef)CFRetain(picture);
}

static void set_int(CFMutableDictionaryRef d, CFStringRef key, int32_t value) {
    CFNumberRef n = CFNumberCreate(NULL, kCFNumberSInt32Type, &value);
    CFDictionarySetValue(d, key, n);
    CFRelease(n);
}

// Makes a session for these sizes unless the current one already fits.
static int prepare(Decoder *d, uint32_t from_w, uint32_t from_h, uint32_t to_w, uint32_t to_h) {
    if (d->session && d->from_w == from_w && d->from_h == from_h && d->to_w == to_w && d->to_h == to_h) return 1;
    drop(d);
    if (CMVideoFormatDescriptionCreate(NULL, kCMVideoCodecType_JPEG, (int32_t)from_w, (int32_t)from_h, NULL, &d->format)) return 0;
    CFMutableDictionaryRef want = CFDictionaryCreateMutable(NULL, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    set_int(want, kCVPixelBufferPixelFormatTypeKey, kCVPixelFormatType_32BGRA);
    set_int(want, kCVPixelBufferWidthKey, (int32_t)to_w);
    set_int(want, kCVPixelBufferHeightKey, (int32_t)to_h);
    const void *key = kVTVideoDecoderSpecification_RequireHardwareAcceleratedVideoDecoder, *yes = kCFBooleanTrue;
    CFDictionaryRef hardware = CFDictionaryCreate(NULL, &key, &yes, 1, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    VTDecompressionOutputCallbackRecord done = { keep, NULL };
    OSStatus bad = VTDecompressionSessionCreate(NULL, d->format, hardware, want, &done, &d->session);
    CFRelease(want);
    CFRelease(hardware);
    if (bad) {
        d->session = NULL;
        drop(d);
        return 0;
    }
    d->from_w = from_w; d->from_h = from_h; d->to_w = to_w; d->to_h = to_h;
    return 1;
}

uint64_t coven_decoder_open(void) { return (uint64_t)calloc(1, sizeof(Decoder)); }

void coven_decoder_close(uint64_t handle) {
    if (!handle) return;
    drop((Decoder *)handle);
    free((Decoder *)handle);
}

// Fills `out` with to_w by to_h RGBA pixels. Returns 1, or 0 when the hardware can't do it.
int32_t coven_decode(uint64_t handle, const uint8_t *jpeg, size_t len, uint32_t from_w, uint32_t from_h, uint32_t to_w, uint32_t to_h, uint8_t *out, size_t out_len) {
    Decoder *d = (Decoder *)handle;
    if (!d || !len || !to_w || !to_h || out_len < (size_t)to_w * to_h * 4 || !prepare(d, from_w, from_h, to_w, to_h)) return 0;
    CMBlockBufferRef block = NULL;
    CMSampleBufferRef sample = NULL;
    CVPixelBufferRef picture = NULL;
    int32_t ok = 0;
    // The bytes are only borrowed: the wait below ends every use of them before this returns.
    if (CMBlockBufferCreateWithMemoryBlock(NULL, (void *)jpeg, len, kCFAllocatorNull, NULL, 0, len, 0, &block)) goto end;
    if (CMSampleBufferCreateReady(NULL, block, d->format, 1, 0, NULL, 1, &len, &sample)) goto end;
    OSStatus bad = VTDecompressionSessionDecodeFrame(d->session, sample, 0, &picture, NULL);
    VTDecompressionSessionWaitForAsynchronousFrames(d->session);
    if (bad || !picture) {
        drop(d);
        goto end;
    }
    if (CVPixelBufferGetWidth(picture) != to_w || CVPixelBufferGetHeight(picture) != to_h) goto end;
    if (CVPixelBufferLockBaseAddress(picture, kCVPixelBufferLock_ReadOnly)) goto end;
    vImage_Buffer src = { CVPixelBufferGetBaseAddress(picture), to_h, to_w, CVPixelBufferGetBytesPerRow(picture) };
    vImage_Buffer dst = { out, to_h, to_w, (size_t)to_w * 4 };
    const uint8_t rgba[4] = { 2, 1, 0, 3 };
    ok = vImagePermuteChannels_ARGB8888(&src, &dst, rgba, kvImageDoNotTile) == kvImageNoError;
    CVPixelBufferUnlockBaseAddress(picture, kCVPixelBufferLock_ReadOnly);
end:
    if (picture) CFRelease(picture);
    if (sample) CFRelease(sample);
    if (block) CFRelease(block);
    return ok;
}
