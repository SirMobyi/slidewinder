#import <Cocoa/Cocoa.h>
#import <WebKit/WebKit.h>
#include "../src/gui.h"
extern "C" const char slw_html[];
@interface WKWebView(P) -(void)_setDrawsBackground:(BOOL)b; @end
@interface Sub:WKWebView @end
@implementation Sub -(BOOL)acceptsFirstResponder{return NO;}-(BOOL)performKeyEquivalent:(NSEvent*)e{return NO;}-(BOOL)acceptsFirstMouse:(NSEvent*)e{return YES;} @end
static bool pump=false;
static void spin(double s){NSDate*end=[NSDate dateWithTimeIntervalSinceNow:s];if(!pump){[[NSRunLoop currentRunLoop]runUntilDate:end];return;}while([end timeIntervalSinceNow]>0){NSEvent*e=[NSApp nextEventMatchingMask:NSEventMaskAny untilDate:[NSDate dateWithTimeIntervalSinceNow:.02] inMode:NSDefaultRunLoopMode dequeue:YES];if(e)[NSApp sendEvent:e];}}
static void cb(void*,const char*){}
static double dark(NSString*f){NSBitmapImageRep*r=[NSBitmapImageRep imageRepWithContentsOfFile:f];if(!r)return -1;double n=0,t=0;for(int y=60;y<r.pixelsHigh-20;y+=9)for(int x=20;x<r.pixelsWide-20;x+=9){NSColor*c=[[r colorAtX:x y:y]colorUsingColorSpace:NSColorSpace.sRGBColorSpace];t++;n+=(c.redComponent+c.greenComponent+c.blueComponent)<1.5;}return n/t;}
int main(){@autoreleasepool{[NSApplication sharedApplication];[NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];[NSApp finishLaunching];
 struct T{const char*n;bool pump,first,sub,bg,real,blend;}ts[]={{"plugin code, runloop only, window shown first",0,1,0,0,1,1},{"plugin code, runloop only, attached first",0,0,0,0,1,1},{"plugin code, events pumped, window shown first",1,1,0,0,1,1},{"plugin code, events pumped, attached first",1,0,0,0,1,1},
 {"plain view, runloop only, shown first",0,1,0,0,0,1},{"plain view, attached first",0,0,0,0,0,1},{"plain + transparent bg, shown first",0,1,0,1,0,1},{"plain + transparent bg, attached first",0,0,0,1,0,1},{"subclass, shown first",0,1,1,0,0,1},{"subclass, attached first",0,0,1,0,0,1},{"plain, no blend mode, shown first",0,1,0,0,0,0},{"plain, no blend mode, attached first",0,0,0,0,0,0}};
 int i=0;for(auto&t:ts){pump=t.pump;NSWindow*w=[[NSWindow alloc]initWithContentRect:NSMakeRect(20,60,960,600) styleMask:NSWindowStyleMaskTitled backing:NSBackingStoreBuffered defer:NO];w.releasedWhenClosed=NO;
  auto show=[&]{[w makeKeyAndOrderFront:nil];[NSApp activateIgnoringOtherApps:YES];};if(t.first){show();spin(.3);}void*g=0;WKWebView*v=nil;
  if(t.real){g=gui_open((__bridge void*)w.contentView,960,600,cb,0);v=(WKWebView*)w.contentView.subviews.lastObject;}else{v=[(t.sub?[Sub class]:[WKWebView class]) alloc];v=[v initWithFrame:NSMakeRect(0,0,960,600)];if(t.bg)[v _setDrawsBackground:NO];NSString*h=[NSString stringWithUTF8String:slw_html];if(!t.blend)h=[h stringByReplacingOccurrencesOfString:@"mix-blend-mode:screen;" withString:@""];[v loadHTMLString:h baseURL:nil];[w.contentView addSubview:v];}
  if(!t.first)show();spin(3);__block NSString*vis=@"?";[v evaluateJavaScript:@"document.visibilityState" completionHandler:^(id x,NSError*){vis=[x description];}];spin(.4);
  NSString*f=[NSString stringWithFormat:@"build/diag-%02d.png",i++];auto cap=[&]{NSTask*k=[NSTask launchedTaskWithLaunchPath:@"/usr/sbin/screencapture" arguments:@[@"-x",@"-o",[NSString stringWithFormat:@"-l%ld",(long)w.windowNumber],f]];[k waitUntilExit];return dark(f);};
  double a=cap();[v setNeedsDisplay:YES];spin(.3);printf("%-50s drawn %.2f  page %s  occlusion visible %d\n",t.n,a,vis.UTF8String,(int)((w.occlusionState&NSWindowOcclusionStateVisible)!=0));fflush(stdout);if(g)gui_close(g);[w close];spin(.3);}
}}
