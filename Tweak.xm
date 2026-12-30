#import <UIKit/UIKit.h>
#import <QuartzCore/QuartzCore.h>
#import <WebKit/WebKit.h>
#import <objc/runtime.h>
#import "Game.h"
#import "Render.h"
#import "IntroColors.h"
#import "TriggerWords.h"
#import "SPAudio.h"
#include <stdlib.h>
#include <math.h>

static UIWindow *gameWindow;
static __weak UIWindow *previousWindow;
static NSTimeInterval lastClose;

// Seven-color palette for the per-letter intro shimmer; drawn procedurally.
static UIColor *SPIntroTint(int n) {
 static NSArray<UIColor *> *colors; static dispatch_once_t once;
 dispatch_once(&once, ^{ colors=@[[UIColor colorWithRed:.24 green:.80 blue:.90 alpha:1], [UIColor colorWithRed:.95 green:.79 blue:.28 alpha:1], [UIColor colorWithRed:.69 green:.50 blue:.91 alpha:1], [UIColor colorWithRed:.37 green:.79 blue:.58 alpha:1], [UIColor colorWithRed:.93 green:.43 blue:.47 alpha:1], [UIColor colorWithRed:.33 green:.59 blue:.94 alpha:1], [UIColor colorWithRed:.96 green:.62 blue:.32 alpha:1]]; });
 return colors[((n%7)+7)%7];
}
// Custom original 5x7 bitmaps for captions, score and board messages.
static void PixelText(NSString *text,CGPoint origin,CGFloat scale,UIColor *color) {
 static NSDictionary *glyphs;static dispatch_once_t once;dispatch_once(&once,^{glyphs=@{@"0":@"01110100011001110101110011000101110",
 @"1":@"00100011000010000100001000010001110",
 @"2":@"01110100010000100010001000100011111",
 @"3":@"11110000010000101110000010000111110",
 @"4":@"00010001100101010010111110001000010",
 @"5":@"11111100001000011110000010000111110",
 @"6":@"01110100001000011110100011000101110",
 @"7":@"11111000010001000100010000100001000",
 @"8":@"01110100011000101110100011000101110",
 @"9":@"01110100011000111111000010000101110",
 @"A":@"01110100011000111111100011000110001",
 @"B":@"11110100011000111110100011000111110",
 @"C":@"01111100001000010000100001000001111",
 @"D":@"11110100011000110001100011000111110",
 @"E":@"11111100001000011110100001000011111",
 @"F":@"11111100001000011110100001000010000",
 @"G":@"01111100001000010111100011000101110",
 @"H":@"10001100011000111111100011000110001",
 @"I":@"11111001000010000100001000010011111",
 @"J":@"00100001000010000100001001010001100",
 @"K":@"10001100101010011000101001001010001",
 @"L":@"10000100001000010000100001000011111",
 @"M":@"10001110111010110101100011000110001",
 @"N":@"10001110011100110101100111001110001",
 @"O":@"01110100011000110001100011000101110",
 @"P":@"11110100011000111110100001000010000",
 @"Q":@"01110100011000110001101011001001101",
 @"R":@"11110100011000111110101001001010001",
 @"S":@"01111100001000001110000010000111110",
 @"T":@"11111001000010000100001000010000100",
 @"U":@"10001100011000110001100011000101110",
 @"V":@"10001100011000110001100010101000100",
 @"W":@"10001100011000110101101011010101010",
 @"X":@"10001100010101000100010101000110001",
 @"Y":@"10001100010101000100001000010000100",
 @"Z":@"11111000010001000100010001000011111",
 @"-":@"00000000000000001110000000000000000",
 @"!":@"00100001000010000100001000000000100",
 @".":@"00000000000000000000000000000000100",
 @":":@"00000001000010000000001000010000000",
 @"?":@"01110100010000100010001000000000100"};});
 [color setFill];for(NSUInteger n=0;n<text.length;n++){
  NSString *glyph=glyphs[[text substringWithRange:NSMakeRange(n,1)]];if(!glyph)continue;
  for(int y=0;y<7;y++)for(int x=0;x<5;x++)if([glyph characterAtIndex:y*5+x]=='1')UIRectFill(CGRectMake(origin.x+(n*6+x)*scale,origin.y+y*scale,scale,scale));
 }
}
static void RetroPanel(CGRect rect) {
 [[UIColor colorWithRed:.28 green:.40 blue:.64 alpha:1] setFill];UIRectFill(rect);
 [[UIColor colorWithRed:.78 green:.84 blue:.96 alpha:1] setFill];UIRectFill(CGRectInset(rect,1,1));
 [[UIColor colorWithRed:.055 green:.075 blue:.14 alpha:1] setFill];UIRectFill(CGRectInset(rect,3,3));
}
// Flappy board: renders the 144x256 RGBA pixel-art framebuffer scaled with
// nearest-neighbour sampling. A touch anywhere on the field is a flap.
@interface SPFlappyBoard : UIView {
 uint8_t *_pixels;
}
@property(nonatomic,assign) FLGame *game;
@property(nonatomic,copy) void (^onTap)(void);
@end
@implementation SPFlappyBoard
- (instancetype)init {
 if((self=[super init])){
  self.backgroundColor=UIColor.clearColor;self.opaque=NO;self.contentMode=UIViewContentModeRedraw;self.multipleTouchEnabled=NO;self.exclusiveTouch=YES;
  _pixels=(uint8_t *)calloc((size_t)FL_W*FL_H*4,1);
  self.isAccessibilityElement=YES;self.accessibilityLabel=@"Поле Flappy Bird";self.accessibilityHint=@"Коснитесь, чтобы взлететь";self.accessibilityTraits=UIAccessibilityTraitButton;
 }
 return self;
}
- (BOOL)accessibilityActivate {if(self.onTap)self.onTap();return YES;}
- (void)touchesBegan:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {if(self.onTap)self.onTap();}
- (void)drawRect:(CGRect)rect {
 FLGame *g=self.game;if(!g||!_pixels)return;
 CGSize size=self.bounds.size;if(size.width<8.0||size.height<8.0)return;
 CGContextRef c=UIGraphicsGetCurrentContext();if(!c)return;
 flRender(g,_pixels);
 CGColorSpaceRef space=CGColorSpaceCreateDeviceRGB();
 CGDataProviderRef provider=CGDataProviderCreateWithData(NULL,_pixels,(size_t)FL_W*FL_H*4,NULL);
 CGImageRef image=CGImageCreate(FL_W,FL_H,8,32,FL_W*4,space,(CGBitmapInfo)(kCGImageAlphaPremultipliedLast|kCGBitmapByteOrder32Big),provider,NULL,true,kCGRenderingIntentDefault);
 CGDataProviderRelease(provider);CGColorSpaceRelease(space);if(!image)return;
 CGFloat scale=MIN((size.width-8.0)/FL_W,(size.height-8.0)/FL_H);
 if(scale>0.0){
  CGFloat drawW=FL_W*scale,drawH=FL_H*scale;
  CGFloat ox=round((size.width-drawW)/2.0),oy=round((size.height-drawH)/2.0);
  RetroPanel(CGRectMake(ox-3,oy-3,drawW+6,drawH+6));
  CGContextSaveGState(c);
  CGContextSetInterpolationQuality(c,kCGInterpolationNone);
  CGContextDrawImage(c,CGRectMake(ox,oy,drawW,drawH),image);
  CGContextRestoreGState(c);
 }
 CGImageRelease(image);
 (void)rect;
}
- (void)dealloc {free(_pixels);}
@end
// Custom, bevelled arcade keys with original pixel captions.
static CGRect SPDrawBevelKey(CGRect r,BOOL pressed,UIColor *base) {
 CGFloat b=pressed?1.0:3.0,dy=pressed?2.0:0.0;
 CGRect body=CGRectOffset(r,0,dy);
 [base setFill];UIRectFill(body);
 [[UIColor colorWithWhite:1 alpha:.36] setFill];
 UIRectFill(CGRectMake(body.origin.x,body.origin.y,body.size.width,b));
 UIRectFill(CGRectMake(body.origin.x,body.origin.y,b,body.size.height));
 [[UIColor colorWithWhite:0 alpha:.55] setFill];
 UIRectFill(CGRectMake(body.origin.x,CGRectGetMaxY(body)-b,body.size.width,b));
 UIRectFill(CGRectMake(CGRectGetMaxX(body)-b,body.origin.y,b,body.size.height));
 return body;
}
@interface SPControl : UIButton
@property(nonatomic,copy) NSString *caption;
@property(nonatomic,assign) BOOL utility;
@property(nonatomic,assign) BOOL prominent;
@property(nonatomic,copy) void (^activation)(void);
- (void)activate;
@end
@implementation SPControl
- (void)activate {if(self.activation)self.activation();}
- (void)setHighlighted:(BOOL)value {[super setHighlighted:value];[self setNeedsDisplay];}
// Forgiving hit area: taps slightly outside the visual key still land on it.
- (BOOL)pointInside:(CGPoint)point withEvent:(UIEvent *)event {
 return CGRectContainsPoint(CGRectInset(self.bounds,-4,-6),point);
}
- (void)drawRect:(CGRect)r {
 UIColor *base=self.prominent?[UIColor colorWithRed:.12 green:.28 blue:.64 alpha:1]:[UIColor colorWithRed:.14 green:.19 blue:.31 alpha:1];
 CGRect body=SPDrawBevelKey(self.bounds,self.highlighted,base);
 NSString *caption=self.caption?:@"";
 CGFloat scale=MIN((self.utility?2.0:3.0),(body.size.width-10)/MAX(1.0,(caption.length*6-1.0)));
 scale=scale>=1.0?floor(scale*2)/2:1.0;
 CGFloat textWidth=(caption.length*6-1)*scale;
 PixelText(caption,CGPointMake(round(CGRectGetMidX(body)-textWidth/2),round(CGRectGetMidY(body)-7*scale/2)),scale,UIColor.whiteColor);
 (void)r;
}
@end
@interface SPGameController : UIViewController {
 FLGame _game; BOOL _paused; double _lastTick; double _accumulator; int _best; BOOL _appeared; BOOL _closing; BOOL _entryRunning; BOOL _introColorsActive; double _introColorsStarted;
}
@property(nonatomic,strong) CADisplayLink *link;
@property(nonatomic,strong) SPAudio *audio;
@property(nonatomic,strong) SPControl *soundButton;
@property(nonatomic,strong) UIStackView *surface;
@property(nonatomic,strong) UIButton *pauseButton;
@property(nonatomic,strong) SPFlappyBoard *board;
@property(nonatomic,strong) SPControl *flapButton;
@property(nonatomic,strong) NSLayoutConstraint *flapHeight;
@property(nonatomic,strong) UILabel *logo;
@property(nonatomic,strong) UILabel *introWord;
@property(nonatomic,strong) UIFont *entryFont;
@property(nonatomic,copy) NSAttributedString *introLogoOriginal;
@property(nonatomic,copy) NSAttributedString *introWordOriginal;
@property(nonatomic,copy) NSString *entryWord;
@property(nonatomic,strong) UIImage *entryImage;
@property(nonatomic,assign) CGRect entryRect;
@property(nonatomic,strong) UILabel *status;
@end
@implementation SPGameController
- (void)viewDidLoad {
 [super viewDidLoad]; __weak __typeof__(self) weakSelf=self; self.view.backgroundColor=[UIColor colorWithWhite:.075 alpha:1];
 self.audio=[SPAudio new];
 _lastTick=CACurrentMediaTime();
 NSUserDefaults *d=NSUserDefaults.standardUserDefaults;NSData *save=[d dataForKey:@"SelectFlappy.state.v1"];
 BOOL valid=NO;
 if(save.length==sizeof(FLGame)){
  FLGame temp;[save getBytes:&temp length:sizeof temp];valid=flGameValid(&temp);
  if(valid){_game=temp;_game.events=0;}
 }
 if(!valid)flGameNew(&_game,arc4random());
 _paused=valid&&_game.phase!=FL_PHASE_OVER;
 _best=(int)[d integerForKey:@"SelectFlappy.best.v1"];if(_best<0)_best=0;_game.best=MAX(_game.best,_best);
 UIScrollView *scroll=[[UIScrollView alloc]init];scroll.translatesAutoresizingMaskIntoConstraints=NO;scroll.delaysContentTouches=NO;scroll.canCancelContentTouches=NO;scroll.bounces=NO;scroll.alwaysBounceVertical=NO;scroll.alwaysBounceHorizontal=NO;scroll.showsVerticalScrollIndicator=NO;scroll.contentInsetAdjustmentBehavior=UIScrollViewContentInsetAdjustmentNever;[self.view addSubview:scroll];
 UIStackView *root=[[UIStackView alloc]init];self.surface=root;root.axis=UILayoutConstraintAxisVertical;root.spacing=6;root.semanticContentAttribute=UISemanticContentAttributeForceLeftToRight;root.translatesAutoresizingMaskIntoConstraints=NO;[scroll addSubview:root];
 UILayoutGuide *safe=self.view.safeAreaLayoutGuide;
 [NSLayoutConstraint activateConstraints:@[[scroll.leadingAnchor constraintEqualToAnchor:safe.leadingAnchor],[scroll.trailingAnchor constraintEqualToAnchor:safe.trailingAnchor],[scroll.topAnchor constraintEqualToAnchor:safe.topAnchor],[scroll.bottomAnchor constraintEqualToAnchor:safe.bottomAnchor],[root.leadingAnchor constraintEqualToAnchor:scroll.contentLayoutGuide.leadingAnchor constant:16],[root.trailingAnchor constraintEqualToAnchor:scroll.contentLayoutGuide.trailingAnchor constant:-16],[root.topAnchor constraintEqualToAnchor:scroll.contentLayoutGuide.topAnchor constant:6],[root.bottomAnchor constraintEqualToAnchor:scroll.contentLayoutGuide.bottomAnchor constant:-6],[root.widthAnchor constraintEqualToAnchor:scroll.frameLayoutGuide.widthAnchor constant:-32],[root.heightAnchor constraintGreaterThanOrEqualToAnchor:scroll.frameLayoutGuide.heightAnchor constant:-12]]];
 NSLayoutConstraint *preferredHeight=[root.heightAnchor constraintEqualToAnchor:scroll.frameLayoutGuide.heightAnchor constant:-12];preferredHeight.priority=750;preferredHeight.active=YES;
 UILabel *title=[[UILabel alloc]init];self.logo=title;UIFont *font=[UIFont systemFontOfSize:34 weight:UIFontWeightBlack];UIFontDescriptor *fd=[font.fontDescriptor fontDescriptorWithSymbolicTraits:UIFontDescriptorTraitItalic];if(fd)font=[UIFont fontWithDescriptor:fd size:34];
 NSString *heading=self.entryWord.length?[self.entryWord uppercaseString]:@"FLAPPY BIRD";
 title.attributedText=[[NSAttributedString alloc]initWithString:heading attributes:@{NSFontAttributeName:font,NSKernAttributeName:@(-1.0),NSForegroundColorAttributeName:[UIColor colorWithRed:1 green:.84 blue:.20 alpha:1],NSStrokeColorAttributeName:[UIColor colorWithWhite:.98 alpha:1],NSStrokeWidthAttributeName:@(-2)}];title.accessibilityLabel=heading;title.textAlignment=NSTextAlignmentCenter;title.adjustsFontSizeToFitWidth=YES;title.minimumScaleFactor=.5;
 UIView *leftBalance=[UIView new];[leftBalance.widthAnchor constraintEqualToConstant:48].active=YES;
 self.soundButton=(SPControl *)[self button:@"Звук" caption:self.audio.enabled?@"SND":@"OFF" utility:YES prominent:self.audio.enabled action:^{[weakSelf toggleSound];}];[self.soundButton.widthAnchor constraintEqualToConstant:48].active=YES;
 self.soundButton.accessibilityLabel=self.audio.enabled?@"Выключить звуки":@"Включить звуки";
 UIStackView *headingRow=[[UIStackView alloc]initWithArrangedSubviews:@[leftBalance,title,self.soundButton]];headingRow.spacing=8;[headingRow.heightAnchor constraintEqualToConstant:44].active=YES;[root addArrangedSubview:headingRow];
 self.pauseButton=[self button:@"Пауза" caption:@"PAUSE" utility:YES prominent:YES action:^{[weakSelf pauseAction];}];
 NSArray *utilities=@[self.pauseButton,[self button:@"Новая игра" caption:@"RESET" utility:YES prominent:NO action:^{[weakSelf restartAction];}],[self button:@"Выйти" caption:@"EXIT" utility:YES prominent:NO action:^{[weakSelf closeGame];}]];
 UIStackView *toolbar=[[UIStackView alloc]initWithArrangedSubviews:utilities];toolbar.spacing=8;toolbar.distribution=UIStackViewDistributionFillEqually;[toolbar.heightAnchor constraintEqualToConstant:44].active=YES;[root addArrangedSubview:toolbar];
 // The board is the only flexible row, so the whole game fits without scrolling.
 self.board=[[SPFlappyBoard alloc]init];self.board.game=&_game;self.board.onTap=^{[weakSelf tapFlap];};
 [self.board setContentHuggingPriority:1 forAxis:UILayoutConstraintAxisVertical];[self.board setContentCompressionResistancePriority:100 forAxis:UILayoutConstraintAxisVertical];
 [self.board.heightAnchor constraintGreaterThanOrEqualToConstant:150].active=YES;[root addArrangedSubview:self.board];
 self.status=[[UILabel alloc]init];self.status.font=[UIFont systemFontOfSize:14 weight:UIFontWeightMedium];self.status.textColor=[UIColor colorWithWhite:.78 alpha:1];self.status.textAlignment=NSTextAlignmentCenter;[self.status.heightAnchor constraintEqualToConstant:20].active=YES;self.status.adjustsFontSizeToFitWidth=YES;self.status.minimumScaleFactor=.85;self.status.lineBreakMode=NSLineBreakByTruncatingTail;[root addArrangedSubview:self.status];
 // One large FLAP key under the field; the whole board is tappable too.
 SPControl *flap=(SPControl *)[self button:@"Взлететь" caption:@"FLAP" utility:NO prominent:YES action:^{[weakSelf tapFlap];}];
 self.flapButton=flap;self.flapHeight=[flap.heightAnchor constraintEqualToConstant:100.0];self.flapHeight.active=YES;[root addArrangedSubview:flap];
 [NSNotificationCenter.defaultCenter addObserver:self selector:@selector(background:) name:UIApplicationWillResignActiveNotification object:nil];
 self.link=[CADisplayLink displayLinkWithTarget:self selector:@selector(tick:)];self.link.preferredFramesPerSecond=60;[self.link addToRunLoop:NSRunLoop.mainRunLoop forMode:NSRunLoopCommonModes];
 [self refresh];
}
- (void)viewDidLayoutSubviews {
 [super viewDidLayoutSubviews];
 // Keep the field large while leaving a comfortable thumb target for FLAP.
 CGFloat h=self.view.bounds.size.height,target=h<600.0?88.0:(h<720.0?100.0:112.0);
 if(fabs(self.flapHeight.constant-target)>0.5)self.flapHeight.constant=target;
}
- (NSAttributedString *)introText:(NSAttributedString *)base elapsed:(double)elapsed {
 if(!base.length)return base;
 NSMutableAttributedString *text=[base mutableCopy];__block NSUInteger letter=0;
 [base.string enumerateSubstringsInRange:NSMakeRange(0,base.length) options:NSStringEnumerationByComposedCharacterSequences usingBlock:^(NSString *substring,NSRange range,NSRange enclosing,BOOL *stop){
  SPIntroColorSample sample=SPIntroColorAt(letter++,elapsed);
  CGFloat r0=0,g0=0,b0=0,a0=1,r1=0,g1=0,b1=0,a1=1;
  [SPIntroTint(sample.from) getRed:&r0 green:&g0 blue:&b0 alpha:&a0];
  [SPIntroTint(sample.to) getRed:&r1 green:&g1 blue:&b1 alpha:&a1];
  UIColor *color=[UIColor colorWithRed:r0+(r1-r0)*sample.mix green:g0+(g1-g0)*sample.mix blue:b0+(b1-b0)*sample.mix alpha:1];
  [text addAttribute:NSForegroundColorAttributeName value:color range:range];
 }];return text;
}
- (void)startIntroColors {
 if(UIAccessibilityIsReduceMotionEnabled())return;
 self.introLogoOriginal=[self.logo.attributedText copy];self.introWordOriginal=[self.introWord.attributedText copy];
 _introColorsStarted=NSProcessInfo.processInfo.systemUptime;_introColorsActive=YES;[self updateIntroColors];
}
- (void)updateIntroColors {
 if(!_introColorsActive)return;
 if(_closing||UIAccessibilityIsReduceMotionEnabled()||UIApplication.sharedApplication.applicationState!=UIApplicationStateActive){[self stopIntroColors];return;}
 double elapsed=NSProcessInfo.processInfo.systemUptime-_introColorsStarted;
 self.logo.attributedText=[self introText:self.introLogoOriginal elapsed:elapsed];
 if(self.introWord)self.introWord.attributedText=[self introText:self.introWordOriginal elapsed:elapsed];
}
- (void)stopIntroColors {
 _introColorsActive=NO;
 if(self.introLogoOriginal)self.logo.attributedText=self.introLogoOriginal;
 if(self.introWordOriginal)self.introWord.attributedText=self.introWordOriginal;
 self.introLogoOriginal=nil;self.introWordOriginal=nil;
}
- (void)finishEntry {
 [self stopIntroColors];[self.introWord removeFromSuperview];self.introWord=nil;
 self.logo.alpha=1;_entryRunning=NO;self.surface.userInteractionEnabled=!_closing;self.entryImage=nil;self.entryFont=nil;
}
- (void)viewDidAppear:(BOOL)animated {
 [super viewDidAppear:animated];if(_appeared)return;_appeared=YES;[self.view layoutIfNeeded];
 BOOL reduce=UIAccessibilityIsReduceMotionEnabled();self.surface.alpha=0;_entryRunning=YES;self.surface.userInteractionEnabled=NO;
 BOOL fly=!reduce&&self.entryImage&&!CGRectIsNull(self.entryRect)&&!CGRectIsEmpty(self.entryRect);
 if(!fly){[self startIntroColors];[UIView animateWithDuration:reduce?.15:.30 animations:^{self.surface.alpha=1;} completion:^(BOOL done){[self finishEntry];}];return;}
 self.logo.alpha=0;
 UILabel *word=[[UILabel alloc]initWithFrame:self.entryRect];self.introWord=word;word.backgroundColor=UIColor.clearColor;word.userInteractionEnabled=NO;word.isAccessibilityElement=NO;
 word.attributedText=[[NSAttributedString alloc]initWithString:self.entryWord?:@"" attributes:@{NSFontAttributeName:self.entryFont?:[UIFont systemFontOfSize:17]}];
 word.layer.shadowColor=UIColor.whiteColor.CGColor;word.layer.shadowOpacity=.4;word.layer.shadowRadius=5;[self.view addSubview:word];
 CGRect logoText=[self.logo textRectForBounds:self.logo.bounds limitedToNumberOfLines:1];
 CGRect destination=[self.logo convertRect:logoText toView:self.view];
 CGFloat scale=MIN(destination.size.width/MAX(1,self.entryRect.size.width),destination.size.height/MAX(1,self.entryRect.size.height));
 [self startIntroColors];
 [UIView animateWithDuration:.30 animations:^{self.surface.alpha=1;}];
 [UIView animateWithDuration:.62 delay:0 usingSpringWithDamping:.91 initialSpringVelocity:.1 options:0 animations:^{word.center=CGPointMake(CGRectGetMidX(destination),CGRectGetMidY(destination));word.transform=CGAffineTransformMakeScale(scale,scale);} completion:^(BOOL done){[self finishEntry];}];
 [UIView animateWithDuration:.20 delay:.42 options:0 animations:^{word.alpha=0;self.logo.alpha=1;} completion:nil];
}
- (UIButton *)button:(NSString *)name caption:(NSString *)caption utility:(BOOL)utility prominent:(BOOL)prominent action:(void(^)(void))action {
 SPControl *b=(SPControl *)[SPControl buttonWithType:UIButtonTypeCustom];b.caption=caption;b.utility=utility;b.prominent=prominent;b.backgroundColor=UIColor.clearColor;b.accessibilityLabel=name;b.exclusiveTouch=YES;
 b.activation=action;[b addTarget:b action:@selector(activate) forControlEvents:UIControlEventTouchDown];return b;
}
- (void)toggleSound {
 self.audio.enabled=!self.audio.enabled;[NSUserDefaults.standardUserDefaults setBool:self.audio.enabled forKey:@"SelectFlappy.sound.enabled.v1"];
 self.soundButton.caption=self.audio.enabled?@"SND":@"OFF";self.soundButton.prominent=self.audio.enabled;self.soundButton.accessibilityLabel=self.audio.enabled?@"Выключить звуки":@"Включить звуки";[self.soundButton setNeedsDisplay];
 if(self.audio.enabled)[self.audio play:SPFX_FLAP];
}
- (void)processEvents {
 unsigned ev=_game.events;_game.events=0;if(!ev)return;
 if(ev&FL_EV_HIT)[self.audio play:SPFX_HIT];
 if(ev&FL_EV_DIE)[self.audio play:SPFX_DIE];
 if(ev&FL_EV_SCORE)[self.audio play:SPFX_SCORE];
 if(ev&FL_EV_FLAP)[self.audio play:SPFX_FLAP];
}
// Every tap on the field or the FLAP key flies on touch-down.
- (void)tapFlap {
 if(_closing||_entryRunning||_paused)return;
 if(_game.phase==FL_PHASE_OVER&&_game.stateTime<=0.45)return;
 flPrimaryAction(&_game);[self processEvents];[self persist];[self refresh];
}
- (void)pauseAction {
 if(_closing||_game.phase==FL_PHASE_OVER)return;
 _paused=!_paused;_accumulator=0.0;_lastTick=CACurrentMediaTime();self.link.paused=_paused;
 [self persist];[self refresh];
}
- (void)restartAction {
 if(_closing)return;
 BOOL wasPaused=_paused;_paused=YES;_accumulator=0.0;self.link.paused=YES;[self refresh];
 UIAlertController *a=[UIAlertController alertControllerWithTitle:@"Новая игра?" message:@"Текущая партия будет сброшена." preferredStyle:UIAlertControllerStyleAlert];__weak __typeof__(self) w=self;
 [a addAction:[UIAlertAction actionWithTitle:@"Отмена" style:UIAlertActionStyleCancel handler:^(UIAlertAction *x){SPGameController *s=w;if(s){s->_paused=wasPaused;s->_accumulator=0.0;s->_lastTick=CACurrentMediaTime();s.link.paused=wasPaused;[s refresh];}}]];
 [a addAction:[UIAlertAction actionWithTitle:@"Начать" style:UIAlertActionStyleDestructive handler:^(UIAlertAction *x){SPGameController *s=w;if(s){[s persist];flGameNew(&s->_game,arc4random());s->_game.best=s->_best;s->_paused=NO;s->_accumulator=0.0;s->_lastTick=CACurrentMediaTime();s.link.paused=NO;[s persist];[s refresh];}}]];
 [self presentViewController:a animated:YES completion:nil];
}
- (void)tick:(CADisplayLink *)link {
 [self updateIntroColors];
 (void)link;
 double now=CACurrentMediaTime();double frame=now-_lastTick;_lastTick=now;
 if(_paused||_entryRunning){_accumulator=0.0;return;}
 if(!(frame>0.0))return;if(frame>0.1)frame=0.1;
 // Fixed 120 Hz simulation steps keep speed identical on 60 and 120 Hz screens.
 _accumulator+=frame;const double step=1.0/120.0;int guard=0;
 while(_accumulator>=step&&guard++<12){flUpdate(&_game,step);_accumulator-=step;}
 if(guard>=12)_accumulator=0.0;
 unsigned ev=_game.events;
 if(ev){[self processEvents];if(ev&(FL_EV_HIT|FL_EV_DIE|FL_EV_SCORE))[self persist];}
 [self refresh];
}
- (void)refresh {
 _best=MAX(_best,_game.best);_game.best=_best;
 NSString *status;
 if(_game.phase==FL_PHASE_OVER)status=@"Игра окончена · FLAP — заново";
 else if(_paused)status=@"Пауза · нажми PLAY";
 else if(_game.phase==FL_PHASE_READY)status=@"Приготовься!";
 else if(_game.phase==FL_PHASE_DYING)status=@"Ой!";
 else status=@"Тапай по полю или жми FLAP";
 if(![self.status.text isEqualToString:status])self.status.text=status;
 self.board.alpha=_paused?.20:1;
 SPControl *pause=(SPControl *)self.pauseButton;NSString *caption=_paused?@"PLAY":@"PAUSE";
 if(![pause.caption isEqualToString:caption]){pause.caption=caption;pause.accessibilityLabel=_paused?@"Продолжить игру":@"Пауза";[pause setNeedsDisplay];}
 [self.board setNeedsDisplay];
}
- (void)persist {NSUserDefaults *d=NSUserDefaults.standardUserDefaults;_best=MAX(_best,_game.best);_game.best=_best;[d setInteger:_best forKey:@"SelectFlappy.best.v1"];[d setObject:[NSData dataWithBytes:&_game length:sizeof _game] forKey:@"SelectFlappy.state.v1"];}
- (void)background:(NSNotification *)n {
 [self finishEntry];_paused=YES;_accumulator=0.0;[self persist];[self refresh];
 self.link.paused=YES;
}
- (void)closeGame {
 if(_closing)return;_closing=YES;[self finishEntry];[self persist];[self.link invalidate];self.link=nil;[NSNotificationCenter.defaultCenter removeObserver:self];self.view.userInteractionEnabled=NO;
 UIWindow *closingWindow=gameWindow;BOOL reduce=UIAccessibilityIsReduceMotionEnabled();
 [UIView animateWithDuration:reduce?.12:.20 animations:^{self.surface.alpha=0;if(!reduce)self.surface.transform=CGAffineTransformMakeTranslation(0,24);} completion:^(BOOL finished){
  closingWindow.hidden=YES;closingWindow.rootViewController=nil;if(gameWindow==closingWindow)gameWindow=nil;[previousWindow makeKeyWindow];lastClose=NSDate.timeIntervalSinceReferenceDate;
 }];
}
- (UIStatusBarStyle)preferredStatusBarStyle {return UIStatusBarStyleLightContent;}
- (void)dealloc {[self.link invalidate];[NSNotificationCenter.defaultCenter removeObserver:self];}
@end

static BOOL UsableRect(CGRect rect) {
 return !CGRectIsNull(rect)&&!CGRectIsEmpty(rect)&&!CGRectIsInfinite(rect)&&isfinite(rect.origin.x)&&isfinite(rect.origin.y)&&isfinite(rect.size.width)&&isfinite(rect.size.height);
}
static void ShowGame(UIView *source,NSString *selected,CGRect selectedRect,CGFloat webFontSize) {
 if(!NSThread.isMainThread||gameWindow||!TriggerWord(selected)||NSDate.timeIntervalSinceReferenceDate-lastClose<2)return;
 if(UIApplication.sharedApplication.applicationState!=UIApplicationStateActive)return;
 UIWindow *origin=source.window;if(!origin)return;
 UIWindow *overlay=nil;
 if(@available(iOS 13.0,*)){
  UIWindowScene *scene=origin.windowScene;
  if(scene){if(scene.activationState!=UISceneActivationStateForegroundActive)return;overlay=[[UIWindow alloc]initWithWindowScene:scene];overlay.frame=scene.coordinateSpace.bounds;}
 }
 // Legacy iOS 12 and modern apps without scenes both use their own window.
 if(!overlay)overlay=[[UIWindow alloc]initWithFrame:origin.screen.bounds];
 // Render only the recognized word locally. Never capture the surrounding app.
 NSString *word=[selected stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceAndNewlineCharacterSet];
 UIFont *font=[UIFont systemFontOfSize:webFontSize>0?MIN(80,MAX(8,webFontSize)):17];UIColor *color=UIColor.blackColor;if(@available(iOS 13.0,*))color=UIColor.labelColor;
 if([source isKindOfClass:UITextView.class]){font=((UITextView *)source).font?:font;color=((UITextView *)source).textColor?:color;}
 else if([source isKindOfClass:UITextField.class]){font=((UITextField *)source).font?:font;color=((UITextField *)source).textColor?:color;}
 CGRect visible=UsableRect(selectedRect)?CGRectIntersection(selectedRect,source.bounds):CGRectNull;
 CGRect originRect=UsableRect(visible)?[source convertRect:visible toView:origin]:CGRectNull;
 UIImage *wordImage=nil;
 if(UsableRect(originRect)&&originRect.size.width<1500&&originRect.size.height<500){
  UIGraphicsImageRenderer *renderer=[[UIGraphicsImageRenderer alloc]initWithSize:originRect.size];
  wordImage=[renderer imageWithActions:^(UIGraphicsImageRendererContext *context){
   NSMutableParagraphStyle *style=[NSMutableParagraphStyle new];style.alignment=NSTextAlignmentNatural;style.lineBreakMode=NSLineBreakByClipping;
   [word drawInRect:CGRectMake(0,0,originRect.size.width,originRect.size.height) withAttributes:@{NSFontAttributeName:font,NSForegroundColorAttributeName:color,NSParagraphStyleAttributeName:style}];
  }];
 }
 previousWindow=origin;
 gameWindow=overlay;gameWindow.windowLevel=UIWindowLevelNormal+5;if(@available(iOS 13.0,*))gameWindow.overrideUserInterfaceStyle=UIUserInterfaceStyleDark;
 SPGameController *controller=[SPGameController new];controller.entryWord=word;controller.entryFont=font;controller.entryImage=wordImage;controller.entryRect=UsableRect(originRect)?[gameWindow convertRect:originRect fromWindow:origin]:CGRectNull;
 [origin endEditing:YES];gameWindow.rootViewController=controller;[gameWindow makeKeyAndVisible];
}
static char checkKey;
static void CheckSelection(UIView<UITextInput> *view) {
 if(!NSThread.isMainThread||gameWindow)return;
 if([view isKindOfClass:UITextField.class]&&((UITextField *)view).secureTextEntry)return;
 if([view isKindOfClass:UITextView.class]&&((UITextView *)view).secureTextEntry)return;
 NSUInteger generation=[objc_getAssociatedObject(view,&checkKey) unsignedIntegerValue]+1;objc_setAssociatedObject(view,&checkKey,@(generation),OBJC_ASSOCIATION_RETAIN_NONATOMIC);
 __weak UIView<UITextInput> *weak=view;
 dispatch_after(dispatch_time(DISPATCH_TIME_NOW,450*NSEC_PER_MSEC),dispatch_get_main_queue(),^{
  UIView<UITextInput> *v=weak;if(!v||!v.window||[objc_getAssociatedObject(v,&checkKey) unsignedIntegerValue]!=generation)return;
  UITextRange *range=v.selectedTextRange;if(!range||range.empty)return;
  NSInteger length=[v offsetFromPosition:range.start toPosition:range.end];if(length<=0||length>96)return;
  NSString *selected=[v textInRange:range];if(!TriggerWord(selected))return;
  CGRect rect=[v firstRectForRange:range];ShowGame(v,selected,rect,0);
 });
}
@interface SPWebObserver : NSObject<UIGestureRecognizerDelegate>
+ (instancetype)shared;
- (void)selectionGesture:(UILongPressGestureRecognizer *)recognizer;
@end
@implementation SPWebObserver
+ (instancetype)shared {static SPWebObserver *o;static dispatch_once_t once;dispatch_once(&once,^{o=[self new];});return o;}
- (BOOL)gestureRecognizer:(UIGestureRecognizer *)a shouldRecognizeSimultaneouslyWithGestureRecognizer:(UIGestureRecognizer *)b{return YES;}
- (void)selectionGesture:(UILongPressGestureRecognizer *)r {
 if(r.state!=UIGestureRecognizerStateEnded||gameWindow)return;
 __weak WKWebView *weak=(WKWebView *)r.view;
 dispatch_after(dispatch_time(DISPATCH_TIME_NOW,650*NSEC_PER_MSEC),dispatch_get_main_queue(),^{WKWebView *v=weak;if(!v.window||gameWindow)return;
  NSArray *aliases=[SPTriggerAliases().allObjects sortedArrayUsingSelector:@selector(compare:)];
  NSData *data=[NSJSONSerialization dataWithJSONObject:aliases options:0 error:nil];NSString *json=[[NSString alloc]initWithData:data encoding:NSUTF8StringEncoding];
  // Only a recognized name and its local geometry are returned, never arbitrary selected text.
  NSString *script=[NSString stringWithFormat:SPSelectionScriptTemplate,json];
  [v evaluateJavaScript:script completionHandler:^(id result,NSError *error){
   WKWebView *web=weak;if(error||!web.window||![result isKindOfClass:NSDictionary.class])return;
   NSDictionary *d=result;NSString *text=d[@"text"];if(!TriggerWord(text))return;
   CGRect rect=CGRectNull;CGFloat fontSize=17;
   NSArray *geometry=d[@"geometry"];
   if([geometry isKindOfClass:NSArray.class]&&geometry.count==8){
    BOOL numeric=YES;for(id n in geometry)if(![n isKindOfClass:NSNumber.class])numeric=NO;
    if(numeric){CGFloat viewportWidth=[geometry[6] doubleValue];CGFloat scale=viewportWidth>0?web.bounds.size.width/viewportWidth:0;
     if(isfinite(scale)&&scale>0){rect=CGRectMake(web.bounds.origin.x+([geometry[0] doubleValue]-[geometry[4] doubleValue])*scale,web.bounds.origin.y+([geometry[1] doubleValue]-[geometry[5] doubleValue])*scale,[geometry[2] doubleValue]*scale,[geometry[3] doubleValue]*scale);fontSize=[geometry[7] doubleValue]*scale;}
    }
   }
   ShowGame(web,text,rect,fontSize);
  }];
 });
}
@end
%group SelectionHooks
%hook UITextView
- (void)setSelectedTextRange:(UITextRange *)range {%orig;CheckSelection(self);}
- (void)setSelectedRange:(NSRange)range {%orig;CheckSelection(self);}
%end
%hook UITextField
- (void)setSelectedTextRange:(UITextRange *)range {%orig;CheckSelection(self);}
%end
%hook WKWebView
- (void)didMoveToWindow {%orig;static char installed;if(!self.window||objc_getAssociatedObject(self,&installed))return;
 UILongPressGestureRecognizer *r=[[UILongPressGestureRecognizer alloc]initWithTarget:[SPWebObserver shared] action:@selector(selectionGesture:)];r.minimumPressDuration=.5;r.cancelsTouchesInView=NO;r.delaysTouchesBegan=NO;r.delaysTouchesEnded=NO;r.delegate=[SPWebObserver shared];[self addGestureRecognizer:r];objc_setAssociatedObject(self,&installed,@YES,OBJC_ASSOCIATION_RETAIN_NONATOMIC);}
%end
%end
%ctor {@autoreleasepool {
 NSString *bundle=NSBundle.mainBundle.bundleIdentifier;NSString *path=NSBundle.mainBundle.bundlePath;
 if(![path hasSuffix:@".app"]||[bundle isEqualToString:@"com.apple.springboard"]||[bundle isEqualToString:@"com.apple.Preferences"])return;
 if(NSProcessInfo.processInfo.operatingSystemVersion.majorVersion<12)return;
 %init(SelectionHooks);
}}
