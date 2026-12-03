#include "cocoa_bridge.h"
#import <AppKit/AppKit.h>
#import <Cocoa/Cocoa.h>
#import <QuartzCore/CAMetalLayer.h>

namespace CocoaBridge {

namespace {
    void MakeWindowTitleless(NSWindow* cocoa_window) {
        cocoa_window.styleMask |= (NSWindowStyleMaskTitled |
                                   NSWindowStyleMaskResizable |
                                   NSWindowStyleMaskFullSizeContentView);
        cocoa_window.titlebarAppearsTransparent = YES;
        cocoa_window.titleVisibility = NSWindowTitleHidden;

        cocoa_window.movableByWindowBackground = YES;

        [[cocoa_window standardWindowButton:NSWindowCloseButton] setHidden:NO];
        [[cocoa_window standardWindowButton:NSWindowMiniaturizeButton] setHidden:NO];
        [[cocoa_window standardWindowButton:NSWindowZoomButton] setHidden:NO];
    }

}

void AddLayerToWindow(void* native_window_handle, CA::MetalLayer* layer) {
    NSWindow* cocoa_window = (__bridge NSWindow*)native_window_handle;
    CAMetalLayer* native_layer = (__bridge CAMetalLayer*)layer;

    //MakeWindowTitleless(cocoa_window);

    NSView* contentView = [cocoa_window contentView];
    [contentView setWantsLayer:YES];
    [contentView setLayer:native_layer];
    [native_layer setMaximumDrawableCount:2];
    [contentView setNeedsLayout:YES];
}

}
