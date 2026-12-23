// Opens the real plugin panel in a real Mac window, clicks a note, a preset and the slide, and saves screenshots.
#import <Cocoa/Cocoa.h>
#import <WebKit/WebKit.h>
#include "pluginterfaces/base/ipluginbase.h"
#include "pluginterfaces/gui/iplugview.h"
#include "pluginterfaces/vst/ivstcomponent.h"
#include "pluginterfaces/vst/ivstaudioprocessor.h"
#include "pluginterfaces/vst/ivsteditcontroller.h"
#include <cmath>
using namespace Steinberg;using namespace Steinberg::Vst;
static int fails=0;static void ok(bool b,const char*n){printf("%s  %s\n",b?"pass":"FAIL",n);fails+=!b;}
static void spin(double s){[[NSRunLoop currentRunLoop]runUntilDate:[NSDate dateWithTimeIntervalSinceNow:s]];}
static WKWebView*web;static id js(NSString*s){__block id r=nil;__block bool d=false;[web evaluateJavaScript:s completionHandler:^(id x,NSError*e){if(e)NSLog(@"%@",e);r=[x copy];d=true;}];for(int i=0;i<100&&!d;i++)spin(.05);return r;}
static void shot(NSString*f){__block bool d=false;[web takeSnapshotWithConfiguration:nil completionHandler:^(NSImage*im,NSError*){if(im){NSBitmapImageRep*r=[[NSBitmapImageRep alloc]initWithData:im.TIFFRepresentation];[[r representationUsingType:NSBitmapImageFileTypePNG properties:@{}]writeToFile:f atomically:YES];}d=true;}];for(int i=0;i<100&&!d;i++)spin(.05);}
int main(int c,char**v){@autoreleasepool{[NSApplication sharedApplication];[NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];[NSApp finishLaunching];
 CFURLRef u=CFURLCreateFromFileSystemRepresentation(0,(const UInt8*)v[1],strlen(v[1]),true);CFBundleRef b=CFBundleCreate(0,u);ok(b&&CFBundleLoadExecutable(b),"bundle loads");if(!b)return 1;
 auto en=(bool(*)(CFBundleRef))CFBundleGetFunctionPointerForName(b,CFSTR("bundleEntry"));ok(en&&en(b),"bundleEntry");auto gf=(IPluginFactory*(*)())CFBundleGetFunctionPointerForName(b,CFSTR("GetPluginFactory"));PClassInfo ci;gf()->getClassInfo(0,&ci);
 IComponent*k=0;gf()->createInstance(ci.cid,(FIDString)IComponent_iid,(void**)&k);IAudioProcessor*ap=0;IEditController*ec=0;k->queryInterface(IAudioProcessor_iid,(void**)&ap);k->queryInterface(IEditController_iid,(void**)&ec);k->initialize(0);ProcessSetup ps{kRealtime,kSample32,512,48000};ap->setupProcessing(ps);k->setActive(1);
 float L[512],R[512],*ch[2]={L,R};AudioBusBuffers ob;ob.numChannels=2;ob.channelBuffers32=ch;auto play=[&](double sec){double e=0;for(int i=0;i<sec*48000/512;i++){ProcessData d;d.numSamples=512;d.symbolicSampleSize=0;d.numOutputs=1;d.outputs=&ob;ap->process(d);for(float x:L)e+=x*x;if(i%8==0)spin(.02);}return sqrt(e/(sec*48000));};
 for(int pass=0;pass<2;pass++){ // open, use, close, and open again
  IPlugView*w=ec->createView("editor");ViewRect r;w->getSize(&r);NSWindow*win=[[NSWindow alloc]initWithContentRect:NSMakeRect(80,80,r.getWidth(),r.getHeight())styleMask:NSWindowStyleMaskTitled backing:NSBackingStoreBuffered defer:NO];win.releasedWhenClosed=NO;win.title=@"Slidewinder";[win makeKeyAndOrderFront:nil];[NSApp activateIgnoringOtherApps:YES];
  ok(w->isPlatformTypeSupported("NSView")==kResultTrue&&w->attached((__bridge void*)win.contentView,"NSView")==kResultOk,"panel attaches");web=nil;for(NSView*s in win.contentView.subviews)if([s isKindOfClass:[WKWebView class]])web=(WKWebView*)s;ok(web!=nil,"web view present");if(!web)return 1;
  for(int i=0;i<60&&![js(@"document.readyState==='complete'&&typeof S==='function'&&ready===1")boolValue];i++)spin(.25);
  ok([js(@"ready")intValue]==1,"page and plugin talk to each other");ok([js(@"document.getElementById('ho').naturalWidth")intValue]==1800,"artwork decodes");ok(![web acceptsFirstResponder],"space bar stays with the host");
  js(@"(()=>{const k=ks[4],r=k.getBoundingClientRect();k.dispatchEvent(new PointerEvent('pointerdown',{bubbles:true,clientX:r.x+9,clientY:r.y+9}))})();1");spin(.2);double e=play(.6);spin(.2);printf("  level %.4f\n",e);ok(e>.005,"clicking a note makes sound");ok([js(@"ks[4].classList.contains('l')")boolValue],"played note lights up");shot([NSString stringWithFormat:@"build/window-%d-note.png",pass]);
  js(@"document.getElementById('sl').click();1");spin(.2);play(.3);spin(.2);ok(ec->getParamNormalized(13)>.5,"slide button reaches the plugin");ok([js(@"getComputedStyle(document.getElementById('hi')).opacity==1&&getComputedStyle(document.getElementById('ho')).opacity==0")boolValue],"slide artwork moves");shot([NSString stringWithFormat:@"build/window-%d-slide.png",pass]);js(@"document.getElementById('sl').click();dispatchEvent(new PointerEvent('pointerup'));1");spin(.2);play(3);double q=play(.3);printf("  after release %.6f\n",q);ok(q<.001,"note stops on release");ok([js(@"gs.every(g=>getComputedStyle(g).opacity==0)")boolValue],"hole light goes out");
  js(@"load(4);1");spin(.3);ok(fabs(ec->getParamNormalized(9)-.72)<.001&&ec->getParamNormalized(0)>.5,"preset loads");shot([NSString stringWithFormat:@"build/window-%d-preset.png",pass]);
  if(pass==0){spin(1);NSTask*t=[NSTask launchedTaskWithLaunchPath:@"/usr/sbin/screencapture" arguments:@[@"-x",@"-o",[NSString stringWithFormat:@"-l%ld",(long)win.windowNumber],@"build/window-screen.png"]];[t waitUntilExit];
   // control: an ordinary web view of ours, captured the same way, shows whether a blank capture is the machine's doing
   NSWindow*cw=[[NSWindow alloc]initWithContentRect:NSMakeRect(120,120,400,200)styleMask:NSWindowStyleMaskTitled backing:NSBackingStoreBuffered defer:NO];cw.releasedWhenClosed=NO;WKWebView*pw=[[WKWebView alloc]initWithFrame:NSMakeRect(0,0,400,200)];[cw.contentView addSubview:pw];[pw loadHTMLString:@"<body style='background:#c00'><h1>control</h1>" baseURL:nil];[cw makeKeyAndOrderFront:nil];spin(2);
   t=[NSTask launchedTaskWithLaunchPath:@"/usr/sbin/screencapture" arguments:@[@"-x",@"-o",[NSString stringWithFormat:@"-l%ld",(long)cw.windowNumber],@"build/window-control.png"]];[t waitUntilExit];t=[NSTask launchedTaskWithLaunchPath:@"/usr/sbin/screencapture" arguments:@[@"-x",@"build/window-desktop.png"]];[t waitUntilExit];[cw close];}
  js(@"load(0);1");spin(.2);ok(w->removed()==kResultOk,"panel closes");w->release();[win close];spin(.3);}
 k->setActive(0);ap->release();ec->release();k->terminate();k->release();printf("%d failed\n",fails);return fails!=0;}}
