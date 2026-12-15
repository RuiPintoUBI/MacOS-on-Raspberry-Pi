typedef unsigned long size_t;
typedef unsigned long NSUInteger;
typedef unsigned char uint8_t;
typedef unsigned long long uint64_t;
typedef long time_t;
struct timespec { time_t tv_sec; long tv_nsec; };
typedef void *id;
typedef void *SEL;
typedef void *Class;
typedef struct { double r, g, b, a; } MTLClearColor;
typedef struct { NSUInteger x, y, z; } MTLOrigin;
typedef struct { NSUInteger w, h, d; } MTLSize;
typedef struct { MTLOrigin origin; MTLSize size; } MTLRegion;

#define RTLD_NOW 2
#define CLOCK_MONOTONIC 6

extern void *dlopen(const char *path, int mode);
extern void *dlsym(void *handle, const char *symbol);
extern char *dlerror(void);
extern int printf(const char *fmt, ...);
extern int clock_gettime(int clk_id, struct timespec *tp);
extern int setenv(const char *name, const char *value, int overwrite);

int main(void) {
    setenv("MALUM_METAL_APP", "1", 1);
    void *objc = dlopen("/usr/lib/libobjc.A.dylib", RTLD_NOW);
    void *metal = dlopen("/System/Library/Frameworks/Metal.framework/Metal", RTLD_NOW);
    if (!objc || !metal) {
        printf("dlopen failed: %s\n", dlerror());
        return 1;
    }

    Class (*getClass)(const char *) = dlsym(objc, "objc_getClass");
    SEL (*sel)(const char *) = dlsym(objc, "sel_registerName");
    void *msgSend = dlsym(objc, "objc_msgSend");
    id (*createDev)(void) = dlsym(metal, "MTLCreateSystemDefaultDevice");

    id (*msg0)(id, SEL) = (id (*)(id, SEL))msgSend;
    id (*msg1)(id, SEL, id) = (id (*)(id, SEL, id))msgSend;
    const char *(*msg_str)(id, SEL) = (const char *(*)(id, SEL))msgSend;
    uint64_t (*msg_u64)(id, SEL) = (uint64_t (*)(id, SEL))msgSend;
    void (*msg_set_u)(id, SEL, NSUInteger) = (void (*)(id, SEL, NSUInteger))msgSend;
    id (*msg_idx)(id, SEL, NSUInteger) = (id (*)(id, SEL, NSUInteger))msgSend;
    void (*msg_set_cc)(id, SEL, MTLClearColor) = (void (*)(id, SEL, MTLClearColor))msgSend;
    id (*msg_td)(id, SEL, NSUInteger, NSUInteger, NSUInteger, int) =
        (id (*)(id, SEL, NSUInteger, NSUInteger, NSUInteger, int))msgSend;
    void (*msg_getbytes)(id, SEL, void *, NSUInteger, MTLRegion, NSUInteger) =
        (void (*)(id, SEL, void *, NSUInteger, MTLRegion, NSUInteger))msgSend;

    id dev = createDev();
    if (!dev) {
        printf("ERROR: MTLCreateSystemDefaultDevice() returned nil!\n");
        return 1;
    }

    id nameObj = msg0(dev, sel("name"));
    const char *name = nameObj ? msg_str(nameObj, sel("UTF8String")) : "(unknown)";
    uint64_t regId = msg_u64(dev, sel("registryID"));
    printf("Metal Device : %s\n", name);
    printf("Registry ID  : 0x%llx\n", (unsigned long long)regId);

    id queue = msg0(dev, sel("newCommandQueue"));
    if (!queue) {
        printf("ERROR: newCommandQueue returned nil!\n");
        return 1;
    }

    const NSUInteger W = 256, H = 256;
    Class clsTD = getClass("MTLTextureDescriptor");
    id td = msg_td((id)clsTD, sel("texture2DDescriptorWithPixelFormat:width:height:mipmapped:"), 80, W, H, 0);
    msg_set_u(td, sel("setUsage:"), 5);
    msg_set_u(td, sel("setStorageMode:"), 0);

    id tex = msg1(dev, sel("newTextureWithDescriptor:"), td);
    if (!tex) {
        printf("ERROR: newTextureWithDescriptor returned nil!\n");
        return 1;
    }

    Class clsRPD = getClass("MTLRenderPassDescriptor");
    const int PASSES = 50;
    struct timespec t0, t1;
    clock_gettime(CLOCK_MONOTONIC, &t0);

    for (int i = 0; i < PASSES; i++) {
        id cb = msg0(queue, sel("commandBuffer"));
        id rpd = msg0((id)clsRPD, sel("renderPassDescriptor"));
        id atts = msg0(rpd, sel("colorAttachments"));
        id att0 = msg_idx(atts, sel("objectAtIndexedSubscript:"), 0);
        msg1(att0, sel("setTexture:"), tex);
        msg_set_u(att0, sel("setLoadAction:"), 2);
        msg_set_u(att0, sel("setStoreAction:"), 1);
        MTLClearColor cc = {0.25, 0.50, 0.75, 1.0};
        msg_set_cc(att0, sel("setClearColor:"), cc);

        id enc = msg1(cb, sel("renderCommandEncoderWithDescriptor:"), rpd);
        msg0(enc, sel("endEncoding"));
        msg0(cb, sel("commit"));
        msg0(cb, sel("waitUntilCompleted"));
    }

    clock_gettime(CLOCK_MONOTONIC, &t1);
    double ms = (t1.tv_sec - t0.tv_sec) * 1000.0 + (t1.tv_nsec - t0.tv_nsec) / 1e6;

    uint8_t px[4] = {0, 0, 0, 0};
    MTLRegion reg = {{0, 0, 0}, {1, 1, 1}};
    msg_getbytes(tex, sel("getBytes:bytesPerRow:fromRegion:mipmapLevel:"), px, W * 4, reg, 0);

    printf("Completed %d Metal Render Passes (256x256 BGRA8) in %.2f ms (%.2f ms/pass)\n",
           PASSES, ms, ms / PASSES);
    printf("Readback pixel (0,0) BGRA = (%u, %u, %u, %u)  [expected ~(191, 128, 64, 255)]\n",
           px[0], px[1], px[2], px[3]);
    return 0;
}
