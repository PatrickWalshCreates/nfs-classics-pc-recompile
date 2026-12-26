/* SPDX-License-Identifier: GPL-3.0-or-later
 * The launcher's Mac window: the screens of launcher/ui in a web view, and what they ask for (launcher/README.md).
 * The work is done by the kit in the app: mac/launcher_copy.py says what a file is, install.sh builds a game.
 *   clang -fobjc-arc -framework Cocoa -framework WebKit main.m */
#import <Cocoa/Cocoa.h>
#import <WebKit/WebKit.h>
#include <signal.h>
#include <spawn.h>
#include <sys/wait.h>

extern char **environ;

static NSString *const kIDs = @"nfs1 nfs2 nfs3 nfs4 nfs5";
static NSString *const kBundle = @"io.github.sanyokkua.nfs-classics-pc.";     /* mac/assemble_app.sh */
enum { kBarHeight = 56 };                                                    /* #bar in index.html */

@class Launcher;

/* ---- the web view: files dropped anywhere on it are the launcher's, not the page's */
@interface DropWebView : WKWebView
@property (weak) Launcher *launcher;
@end

@interface Launcher : NSObject <NSApplicationDelegate, NSWindowDelegate, WKScriptMessageHandler, WKNavigationDelegate>
@property (strong) NSWindow *window;
@property (strong) DropWebView *web;
@property (strong) NSDictionary *titles;        /* game id -> its app's name */
@property (strong) NSTimer *toolsTimer, *progressTimer;
@property (copy) NSString *lastLine, *stage, *jobGame;
@property pid_t job;                            /* the running build's process group, 0 none */
@property int asked;                            /* the newest file being looked at */
@property BOOL stopping, haveTools;
- (void)sendEvent:(NSDictionary *)e;
- (void)look:(NSString *)path;
@end

@implementation DropWebView
- (BOOL)acceptsFirstMouse:(NSEvent *)event { return YES; }
- (NSString *)fileOf:(id<NSDraggingInfo>)info {
    NSArray *urls = [[info draggingPasteboard] readObjectsForClasses:@[ [NSURL class] ]
                                                             options:@{ NSPasteboardURLReadingFileURLsOnlyKey : @YES }];
    return [(NSURL *)[urls firstObject] path];
}
- (NSDragOperation)draggingEntered:(id<NSDraggingInfo>)info {
    if (![self fileOf:info]) return NSDragOperationNone;
    [self.launcher sendEvent:@{ @"type" : @"over", @"on" : @YES }];
    return NSDragOperationCopy;
}
- (NSDragOperation)draggingUpdated:(id<NSDraggingInfo>)info { return [self fileOf:info] ? NSDragOperationCopy : NSDragOperationNone; }
- (void)draggingExited:(id<NSDraggingInfo>)info { [self.launcher sendEvent:@{ @"type" : @"over", @"on" : @NO }]; }
- (BOOL)prepareForDragOperation:(id<NSDraggingInfo>)info { return YES; }
- (BOOL)performDragOperation:(id<NSDraggingInfo>)info {
    [self.launcher sendEvent:@{ @"type" : @"over", @"on" : @NO }];
    NSString *path = [self fileOf:info];
    if (path) [self.launcher look:path];
    return path != nil;
}
@end

@implementation Launcher

/* ---- where things are */
- (NSString *)resource:(NSString *)name { return [[[NSBundle mainBundle] resourcePath] stringByAppendingPathComponent:name]; }
- (NSString *)support:(NSString *)name {
    return [[NSHomeDirectory() stringByAppendingPathComponent:@"Library/Application Support"] stringByAppendingPathComponent:name];
}
- (NSString *)work:(NSString *)name { return [[self support:@"Need for Speed Classics PC Installer"] stringByAppendingPathComponent:name]; }
- (NSString *)appOf:(NSString *)game {          /* the installed game's app, nil when it is not there */
    NSString *title = self.titles[game];
    if (!title) return nil;
    NSString *name = [title stringByAppendingString:@".app"];
    for (NSString *dir in @[ @"/Applications", [NSHomeDirectory() stringByAppendingPathComponent:@"Applications"] ]) {
        NSString *p = [dir stringByAppendingPathComponent:name];
        if ([[NSFileManager defaultManager] fileExistsAtPath:p]) return p;
    }
    return nil;
}
- (BOOL)old:(NSString *)game {                  /* built from other sources than this app's kit holds */
    NSString *app = [self appOf:game];
    NSString *kit = [NSString stringWithContentsOfFile:[self resource:[NSString stringWithFormat:@"kit/games/%@/build.txt", game]] encoding:NSUTF8StringEncoding error:NULL];
    if (!app || !kit) return NO;
    NSString *has = [NSString stringWithContentsOfFile:[app stringByAppendingPathComponent:@"Contents/Resources/build.txt"] encoding:NSUTF8StringEncoding error:NULL];
    return ![kit isEqualToString:has ?: @""];
}
- (NSArray *)ids { return [kIDs componentsSeparatedByString:@" "]; }
- (NSString *)gameOfBundle:(NSString *)bundle {
    if (![bundle hasPrefix:kBundle]) return nil;
    NSString *g = [bundle substringFromIndex:[kBundle length]];
    return [[self ids] containsObject:g] ? g : nil;
}

/* ---- to the page */
- (void)sendEvent:(NSDictionary *)e {
    NSData *d = [NSJSONSerialization dataWithJSONObject:e options:0 error:NULL];
    NSString *json = d ? [[NSString alloc] initWithData:d encoding:NSUTF8StringEncoding] : nil;
    if (json) [self.web evaluateJavaScript:[NSString stringWithFormat:@"window.nfs && nfs.event(%@)", json] completionHandler:nil];
}
- (void)sendState {
    NSUserDefaults *def = [NSUserDefaults standardUserDefaults];
    NSDictionary *played = [def dictionaryForKey:@"played"] ?: @{};
    NSMutableSet *running = [NSMutableSet set];
    for (NSRunningApplication *a in [[NSWorkspace sharedWorkspace] runningApplications]) {
        NSString *g = [self gameOfBundle:a.bundleIdentifier ?: @""];
        if (g) [running addObject:g];
    }
    NSMutableDictionary *games = [NSMutableDictionary dictionary];
    for (NSString *g in [self ids])
        games[g] = @{ @"installed" : @([self appOf:g] != nil), @"old" : @([self old:g]), @"running" : @([running containsObject:g]), @"played" : played[g] ?: @0 };
    NSString *version = [[NSBundle mainBundle] objectForInfoDictionaryKey:@"CFBundleShortVersionString"] ?: @"";
    [self sendEvent:@{ @"type" : @"state", @"games" : games, @"tools" : @(self.haveTools), @"version" : version,
                       @"selected" : [def stringForKey:@"selected"] ?: @"" }];
}
- (void)failed:(NSString *)text game:(NSString *)game {
    [self sendEvent:@{ @"type" : @"failed", @"error" : text, @"game" : game ?: @"" }];
}

/* ---- small programs: run off the main thread, the output handed back on it */
- (void)run:(NSString *)tool args:(NSArray *)args then:(void (^)(int status, NSData *out))then {
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{
        NSTask *t = [[NSTask alloc] init];
        NSPipe *out = [NSPipe pipe];
        t.launchPath = tool;
        t.arguments = args;
        t.standardOutput = out;
        t.standardError = [NSFileHandle fileHandleWithNullDevice];
        t.standardInput = [NSFileHandle fileHandleWithNullDevice];
        int status = -1;
        NSData *data = nil;
        @try {
            [t launch];
            data = [[out fileHandleForReading] readDataToEndOfFile];
            [t waitUntilExit];
            status = t.terminationStatus;
        } @catch (NSException *e) { NSLog(@"cannot run %@: %@", tool, e); }
        dispatch_async(dispatch_get_main_queue(), ^{ then(status, data); });
    });
}

/* Apple's Command Line Tools: /usr/bin/python3 is only a stand-in that asks for them until they are there */
- (void)checkTools:(void (^)(void))then {
    [self run:@"/bin/bash" args:@[ @"-c", @"xcode-select -p >/dev/null 2>&1 && xcrun -f clang++ >/dev/null 2>&1 && /usr/bin/python3 -c ''" ]
         then:^(int status, NSData *out) {
             self.haveTools = status == 0;
             if (then) then();
         }];
}
- (void)installTools {
    [self run:@"/usr/bin/xcode-select" args:@[ @"--install" ] then:^(int status, NSData *out) {}];
    [self.toolsTimer invalidate];
    self.toolsTimer = [NSTimer scheduledTimerWithTimeInterval:4 target:self selector:@selector(toolsTick:) userInfo:nil repeats:YES];
}
- (void)toolsTick:(NSTimer *)timer {
    [self checkTools:^{
        if (!self.haveTools) return;
        [self.toolsTimer invalidate];
        self.toolsTimer = nil;
        [self sendState];
    }];
}

/* ---- a file or folder from the player */
- (void)look:(NSString *)path {
    if (self.job) return;
    if (!self.haveTools) { [self sendEvent:@{ @"type" : @"tools" }]; return; }
    int mine = ++self.asked;
    [self sendEvent:@{ @"type" : @"checking", @"path" : path }];
    [self run:@"/usr/bin/python3" args:@[ @"-I", @"-B", [self resource:@"kit/mac/launcher_copy.py"], @"identify", path ]
         then:^(int status, NSData *out) {
             if (mine != self.asked) return;
             id r = out.length ? [NSJSONSerialization JSONObjectWithData:out options:0 error:NULL] : nil;
             if (![r isKindOfClass:[NSDictionary class]]) { [self failed:@"That file could not be read." game:nil]; return; }
             NSMutableDictionary *e = [NSMutableDictionary dictionaryWithDictionary:r];
             e[@"type"] = @"identified";
             e[@"path"] = path;
             [self sendEvent:e];
         }];
}
- (void)pick:(NSDictionary *)m {
    if (!self.haveTools) { [self sendEvent:@{ @"type" : @"tools" }]; return; }
    NSOpenPanel *p = [NSOpenPanel openPanel];
    NSString *folder = m[@"cdFor"];
    p.canChooseFiles = YES;
    p.canChooseDirectories = folder == nil;
    p.allowsMultipleSelection = NO;
    p.prompt = @"Choose";
    p.message = folder ? @"Choose the game's disc image (.iso, .mdf, or the .cue)." : @"Choose a disc image, a game folder or a patch.";
    [p beginSheetModalForWindow:self.window completionHandler:^(NSModalResponse r) {
        NSString *path = [[p.URLs firstObject] path];
        if (r != NSModalResponseOK || !path) return;
        if (folder) [self sendEvent:@{ @"type" : @"cd", @"src" : folder, @"path" : path, @"game" : m[@"game"] ?: @"" }];
        else [self look:path];
    }];
}

/* ---- building: install.sh in a process group of its own, so that Stop ends its compilers too */
- (NSString *)lineFile { return [self work:[self.stage isEqual:@"prepare"] ? @"build/prepare.txt" : @"build/progress.txt"]; }
- (NSString *)lastLineOf:(NSString *)file {
    NSString *all = [NSString stringWithContentsOfFile:file encoding:NSUTF8StringEncoding error:NULL];
    return [[[all stringByTrimmingCharactersInSet:[NSCharacterSet newlineCharacterSet]] componentsSeparatedByString:@"\n"] lastObject] ?: @"";
}
- (void)progressTick:(NSTimer *)timer {
    NSString *line = [self lastLineOf:[self lineFile]];
    if (![line length] || [line isEqual:self.lastLine]) return;
    self.lastLine = line;
    NSRange sp = [line rangeOfString:@" "];
    NSString *text = sp.location == NSNotFound ? @"" : [line substringFromIndex:sp.location + 1];
    if ([text hasPrefix:@"ERROR"]) return;
    [self sendEvent:@{ @"type" : @"progress", @"stage" : self.stage, @"pct" : @([line intValue]), @"text" : text }];
}
/* starts argv with extra environment; end gets its exit status on the main thread */
- (BOOL)spawn:(NSArray *)argv env:(NSDictionary *)extra end:(void (^)(int status))end {
    NSMutableDictionary *env = [NSMutableDictionary dictionary];
    [[[NSProcessInfo processInfo] environment] enumerateKeysAndObjectsUsingBlock:^(id k, id v, BOOL *stop) {
        if (![k hasPrefix:@"NFSPC_"]) env[k] = v;
    }];
    [env addEntriesFromDictionary:extra];
    char **a = calloc([argv count] + 1, sizeof *a), **e = calloc([env count] + 1, sizeof *e);
    NSUInteger n = 0;
    for (NSString *s in argv) a[n++] = strdup([s fileSystemRepresentation]);
    n = 0;
    for (NSString *k in env) e[n++] = strdup([[NSString stringWithFormat:@"%@=%@", k, env[k]] UTF8String]);
    posix_spawnattr_t at;
    posix_spawnattr_init(&at);
    posix_spawnattr_setflags(&at, POSIX_SPAWN_SETPGROUP);
    posix_spawnattr_setpgroup(&at, 0);
    pid_t pid = 0;
    int err = posix_spawn(&pid, a[0], NULL, &at, a, e);
    posix_spawnattr_destroy(&at);
    for (char **p = a; *p; p++) free(*p);
    for (char **p = e; *p; p++) free(*p);
    free(a);
    free(e);
    if (err) { NSLog(@"cannot start %@: %s", argv[0], strerror(err)); return NO; }
    self.job = pid;
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY, 0), ^{
        int st = 0;
        while (waitpid(pid, &st, 0) < 0 && errno == EINTR) {}
        int code = WIFEXITED(st) ? WEXITSTATUS(st) : 128;
        dispatch_async(dispatch_get_main_queue(), ^{ self.job = 0; end(code); });
    });
    return YES;
}
- (void)install:(NSDictionary *)m {
    NSString *game = m[@"game"];
    if (self.job || !self.titles[game]) return;
    self.asked++;
    self.stopping = NO;
    self.jobGame = game;
    self.lastLine = nil;
    NSFileManager *fm = [NSFileManager defaultManager];
    [fm createDirectoryAtPath:[self work:@"build"] withIntermediateDirectories:YES attributes:nil error:NULL];
    [fm removeItemAtPath:[self work:@"build/progress.txt"] error:NULL];
    [fm removeItemAtPath:[self work:@"build/prepare.txt"] error:NULL];
    [self.progressTimer invalidate];
    self.progressTimer = [NSTimer scheduledTimerWithTimeInterval:0.3 target:self selector:@selector(progressTick:) userInfo:nil repeats:YES];
    if (m[@"patch"]) {                          /* a disc and its patch: put together first */
        NSString *folder = [self work:@"build/prepared"];
        self.stage = @"prepare";
        BOOL ok = [self spawn:@[ @"/usr/bin/python3", @"-I", @"-B", [self resource:@"kit/mac/launcher_copy.py"], @"prepare", game,
                                 m[@"disc"], m[@"patch"], folder, [self work:@"build/prepare.txt"] ]
                          env:@{}
                          end:^(int status) {
                              if (status || self.stopping) [self ended:status ?: 1];
                              else [self build:@{ @"NFSPC_IMPORT_ISO" : folder }];
                          }];
        if (!ok) [self ended:1];
    } else {
        NSMutableDictionary *env = [NSMutableDictionary dictionary];
        if ([m[@"rebuild"] boolValue]) env[@"NFSPC_REBUILD"] = game;
        else env[@"NFSPC_IMPORT_ISO"] = m[@"src"] ?: @"";
        if (m[@"cd"]) env[@"NFSPC_IMPORT_CD"] = m[@"cd"];
        [self build:env];
    }
}
- (void)build:(NSDictionary *)env {
    NSMutableDictionary *all = [NSMutableDictionary dictionaryWithDictionary:env];
    all[@"NFSPC_NO_UI"] = @"1";
    self.stage = @"install";
    if (![self spawn:@[ @"/bin/bash", [self resource:@"install.sh"] ] env:all end:^(int status) { [self ended:status]; }]) [self ended:1];
}
- (void)ended:(int)status {
    [self progressTick:nil];
    [self.progressTimer invalidate];
    self.progressTimer = nil;
    NSFileManager *fm = [NSFileManager defaultManager];
    [fm removeItemAtPath:[self work:@"build/prepared"] error:NULL];
    NSString *error = @"";
    if (status) {
        /* the half-made copy; the installed game is in "game", which only a finished build replaces */
        [fm removeItemAtPath:[[self support:self.titles[self.jobGame]] stringByAppendingPathComponent:@"game.new"] error:NULL];
        NSString *line = [self lastLineOf:[self lineFile]];
        NSRange r = [line rangeOfString:@"ERROR: "];
        if (r.location != NSNotFound) error = [line substringFromIndex:NSMaxRange(r)];
    }
    [self sendState];
    [self sendEvent:@{ @"type" : @"done", @"ok" : @(status == 0), @"error" : error }];
    if (status == 0 && ![NSApp isActive]) [NSApp requestUserAttention:NSInformationalRequest];
}
- (void)stop {
    if (!self.job) return;
    self.stopping = YES;
    killpg(self.job, SIGTERM);
}

/* ---- playing */
- (void)play:(NSString *)game {
    NSString *app = [self appOf:game];
    if (!app) { [self sendState]; return; }
    NSWorkspaceOpenConfiguration *conf = [NSWorkspaceOpenConfiguration configuration];
    [[NSWorkspace sharedWorkspace] openApplicationAtURL:[NSURL fileURLWithPath:app] configuration:conf
                                      completionHandler:^(NSRunningApplication *a, NSError *err) {
        if (err) dispatch_async(dispatch_get_main_queue(), ^{ [self failed:[err localizedDescription] game:game]; });
    }];
}
- (void)gameStarted:(NSNotification *)n {
    NSString *g = [self gameOfBundle:[n.userInfo[NSWorkspaceApplicationKey] bundleIdentifier] ?: @""];
    if (!g) return;
    NSUserDefaults *def = [NSUserDefaults standardUserDefaults];
    NSMutableDictionary *played = [NSMutableDictionary dictionaryWithDictionary:[def dictionaryForKey:@"played"] ?: @{}];
    played[g] = @((long long)[[NSDate date] timeIntervalSince1970]);
    [def setObject:played forKey:@"played"];
    [self sendState];
}
- (void)gameEnded:(NSNotification *)n {
    if ([self gameOfBundle:[n.userInfo[NSWorkspaceApplicationKey] bundleIdentifier] ?: @""]) [self sendState];
}
- (void)reveal:(NSString *)what game:(NSString *)game {
    NSFileManager *fm = [NSFileManager defaultManager];
    NSString *path = nil;
    BOOL inside = NO;                           /* open the folder itself */
    if ([what isEqual:@"app"]) path = [self appOf:game];
    else if ([what isEqual:@"log"]) path = [self work:@"logs/install.log"];
    else if ([what isEqual:@"licenses"]) { path = [self resource:@"kit/licenses"]; inside = YES; }
    else if ([what isEqual:@"saves"] && self.titles[game]) {
        path = [[self support:self.titles[game]] stringByAppendingPathComponent:@"save"];
        if (![fm fileExistsAtPath:path]) path = [self support:self.titles[game]];
        inside = YES;
    }
    if (!path || ![fm fileExistsAtPath:path]) { [self failed:@"There's nothing there yet." game:game]; return; }
    NSURL *url = [NSURL fileURLWithPath:path];
    if (inside) [[NSWorkspace sharedWorkspace] openURL:url];
    else [[NSWorkspace sharedWorkspace] activateFileViewerSelectingURLs:@[ url ]];
}
- (void)openLink:(NSString *)link {
    NSURL *url = [NSURL URLWithString:link ?: @""];
    if ([url.scheme isEqual:@"https"] && [@[ @"veg.by", @"community.pcgamingwiki.com", @"github.com" ] containsObject:url.host ?: @""])
        [[NSWorkspace sharedWorkspace] openURL:url];
}

/* ---- from the page */
- (void)userContentController:(WKUserContentController *)c didReceiveScriptMessage:(WKScriptMessage *)message {
    NSDictionary *m = message.body;
    if (![m isKindOfClass:[NSDictionary class]]) return;
    NSString *cmd = m[@"cmd"], *game = m[@"game"];
    if ([game isKindOfClass:[NSNull class]]) game = nil;
    if ([cmd isEqual:@"ready"]) [self checkTools:^{ [self sendState]; }];
    else if ([cmd isEqual:@"selected"]) [[NSUserDefaults standardUserDefaults] setObject:game forKey:@"selected"];
    else if ([cmd isEqual:@"pick"]) [self pick:m];
    else if ([cmd isEqual:@"install"]) [self install:m];
    else if ([cmd isEqual:@"stop"]) [self stop];
    else if ([cmd isEqual:@"play"]) [self play:game];
    else if ([cmd isEqual:@"reveal"]) [self reveal:m[@"what"] game:game];
    else if ([cmd isEqual:@"open"]) [self openLink:m[@"url"]];
    else if ([cmd isEqual:@"tools"]) [self installTools];
    else if ([cmd isEqual:@"zoom"]) [self.window performZoom:nil];
    else if ([cmd isEqual:@"drag"]) {
        NSEvent *e = [NSApp currentEvent];
        if (e.type == NSEventTypeLeftMouseDown || e.type == NSEventTypeLeftMouseDragged) [self.window performWindowDragWithEvent:e];
    }
}
- (void)webView:(WKWebView *)w decidePolicyForNavigationAction:(WKNavigationAction *)a decisionHandler:(void (^)(WKNavigationActionPolicy))decide {
    decide([a.request.URL isFileURL] ? WKNavigationActionPolicyAllow : WKNavigationActionPolicyCancel);
}
- (void)webViewWebContentProcessDidTerminate:(WKWebView *)w { [w reload]; }

/* ---- the window: the page goes up to its top edge, with the three buttons in the middle of the page's own bar */
- (void)placeButtons {
    NSButton *close = [self.window standardWindowButton:NSWindowCloseButton];
    NSView *bar = [[close superview] superview];
    if (!bar || ([self.window styleMask] & NSWindowStyleMaskFullScreen)) return;
    NSRect f = bar.frame;
    f.size.height = kBarHeight;
    f.origin.y = self.window.frame.size.height - kBarHeight;
    bar.frame = f;
    CGFloat x = 20;
    for (NSNumber *kind in @[ @(NSWindowCloseButton), @(NSWindowMiniaturizeButton), @(NSWindowZoomButton) ]) {
        NSButton *b = [self.window standardWindowButton:(NSWindowButton)[kind integerValue]];
        [b setFrameOrigin:NSMakePoint(x, (kBarHeight - b.frame.size.height) / 2)];
        x += 22;
    }
}
- (void)windowDidResize:(NSNotification *)n { [self placeButtons]; }
- (void)windowDidExitFullScreen:(NSNotification *)n { [self placeButtons]; }
- (void)windowDidBecomeKey:(NSNotification *)n { [self placeButtons]; [self sendState]; }

- (void)menu {
    NSMenu *bar = [[NSMenu alloc] init], *app = [[NSMenu alloc] init], *win = [[NSMenu alloc] initWithTitle:@"Window"];
    NSString *name = @"Need for Speed Classics";
    [app addItemWithTitle:[@"Hide " stringByAppendingString:name] action:@selector(hide:) keyEquivalent:@"h"];
    [app addItem:[NSMenuItem separatorItem]];
    [app addItemWithTitle:[@"Quit " stringByAppendingString:name] action:@selector(terminate:) keyEquivalent:@"q"];
    [win addItemWithTitle:@"Close" action:@selector(performClose:) keyEquivalent:@"w"];
    [win addItemWithTitle:@"Minimize" action:@selector(performMiniaturize:) keyEquivalent:@"m"];
    for (NSMenu *m in @[ app, win ]) {
        NSMenuItem *i = [[NSMenuItem alloc] initWithTitle:m.title action:NULL keyEquivalent:@""];
        i.submenu = m;
        [bar addItem:i];
    }
    [NSApp setMainMenu:bar];
    [NSApp setWindowsMenu:win];
}
- (void)applicationDidFinishLaunching:(NSNotification *)n {
    NSMutableDictionary *t = [NSMutableDictionary dictionary];
    for (NSString *g in [self ids]) {
        NSData *d = [NSData dataWithContentsOfFile:[self resource:[NSString stringWithFormat:@"kit/games/%@/game.json", g]]];
        NSDictionary *j = d ? [NSJSONSerialization JSONObjectWithData:d options:0 error:NULL] : nil;
        if (j[@"title"]) t[g] = j[@"title"];
    }
    self.titles = t;
    [self menu];
    WKWebViewConfiguration *conf = [[WKWebViewConfiguration alloc] init];
    [conf.userContentController addScriptMessageHandler:self name:@"native"];
    NSRect r = NSMakeRect(0, 0, 1280, 800);
    self.web = [[DropWebView alloc] initWithFrame:r configuration:conf];
    self.web.launcher = self;
    self.web.navigationDelegate = self;
    [self.web registerForDraggedTypes:@[ NSPasteboardTypeFileURL ]];
    self.window = [[NSWindow alloc] initWithContentRect:r
                                              styleMask:NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskMiniaturizable |
                                                        NSWindowStyleMaskResizable | NSWindowStyleMaskFullSizeContentView
                                                backing:NSBackingStoreBuffered defer:NO];
    self.window.releasedWhenClosed = NO;
    self.window.title = @"Need for Speed Classics";
    self.window.titleVisibility = NSWindowTitleHidden;
    self.window.titlebarAppearsTransparent = YES;
    self.window.backgroundColor = [NSColor colorWithSRGBRed:0.047 green:0.055 blue:0.063 alpha:1];
    self.window.appearance = [NSAppearance appearanceNamed:NSAppearanceNameDarkAqua];
    self.window.minSize = NSMakeSize(980, 640);
    self.window.delegate = self;
    self.window.contentView = self.web;
    [self.window center];
    [self.window setFrameAutosaveName:@"launcher"];
    NSURL *ui = [NSURL fileURLWithPath:[self resource:@"ui"] isDirectory:YES];
    [self.web loadFileURL:[ui URLByAppendingPathComponent:@"index.html"] allowingReadAccessToURL:ui];
    NSNotificationCenter *nc = [[NSWorkspace sharedWorkspace] notificationCenter];
    [nc addObserver:self selector:@selector(gameStarted:) name:NSWorkspaceDidLaunchApplicationNotification object:nil];
    [nc addObserver:self selector:@selector(gameEnded:) name:NSWorkspaceDidTerminateApplicationNotification object:nil];
    [self.window makeKeyAndOrderFront:nil];
    [self.window makeFirstResponder:self.web];
    [self placeButtons];
    [NSApp activateIgnoringOtherApps:YES];
}
- (BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication *)app { return YES; }
- (BOOL)mayStopBuild {
    if (!self.job) return YES;
    NSAlert *a = [[NSAlert alloc] init];
    a.messageText = @"A game is still being built";
    a.informativeText = @"Quitting stops it. You can start it again later.";
    [a addButtonWithTitle:@"Keep building"];
    [a addButtonWithTitle:@"Quit"];
    if ([a runModal] == NSAlertFirstButtonReturn) return NO;
    [self stop];
    return YES;
}
- (BOOL)windowShouldClose:(NSWindow *)w { return [self mayStopBuild]; }
- (NSApplicationTerminateReply)applicationShouldTerminate:(NSApplication *)app {
    return self.stopping || [self mayStopBuild] ? NSTerminateNow : NSTerminateCancel;
}
@end

int main(void) {
    @autoreleasepool {
        [NSApplication sharedApplication];
        static Launcher *l;                     /* the app keeps only a weak reference to its delegate */
        l = [[Launcher alloc] init];
        [NSApp setDelegate:l];
        [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];
        [NSApp run];
    }
    return 0;
}
