from pathlib import Path
root=Path(__file__).resolve().parents[1];source=(root/'Tweak.xm').read_text(encoding='utf-8')
# Per-letter intro palette, shared frame source and lifecycle cleanup.
assert 'NSStringEnumerationByComposedCharacterSequences' in source
assert 'SPIntroColorAt(letter++,elapsed)' in source
assert 'SPIntroTint(sample.from)' in source and 'SPIntroTint(sample.to)' in source
assert 'if(UIAccessibilityIsReduceMotionEnabled())return;' in source
assert 'CADisplayLink displayLinkWithTarget:self selector:@selector(tick:)' in source
assert 'self.link.preferredFramesPerSecond=60' in source
assert 'timerWithTimeInterval:' not in source
assert '- (void)tick:(CADisplayLink *)link {\n [self updateIntroColors];' in source
assert '- (void)background:(NSNotification *)n {\n [self finishEntry];' in source
assert '_closing=YES;[self finishEntry];' in source
assert 'self.introLogoOriginal=nil;self.introWordOriginal=nil;' in source
assert source.count('displayLinkWithTarget:')==1
assert 'animationRepeatCount' not in source
# Controls react on touch-down, with forgiving hit areas.
assert 'forControlEvents:UIControlEventTouchDown' in source
assert 'UIControlEventTouchUpInside' not in source
assert 'UIControlEventTouchDownRepeat' not in source
assert 'pointInside:(CGPoint)point withEvent:(UIEvent *)event' in source
assert 'CGRectInset(self.bounds,-4,-6)' in source
# Flappy board: the whole field is one tappable view; no drag or swipe controls.
assert '@interface SPFlappyBoard : UIView' in source
assert 'touchesBegan:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event' in source
assert 'if(self.onTap)self.onTap();' in source
assert 'accessibilityActivate' in source
assert 'touchesMoved:' not in source
assert 'touchesEnded:' not in source
assert 'touchesCancelled:' not in source
assert 'UIPanGestureRecognizer alloc' not in source
assert 'UISwipeGestureRecognizer' not in source
assert 'SPDPad' not in source
# Frame pacing: 60 Hz display link feeding fixed 120 Hz simulation steps.
assert 'while(_accumulator>=step&&guard++<12)' in source
assert 'const double step=1.0/120.0' in source
assert 'CACurrentMediaTime()' in source
assert 'frame>0.1' in source
assert 'UIGestureRecognizerStateEnded' in source
assert 'self.link.paused=_paused;' in source
assert 'self.link.paused=YES' in source
assert '.link.paused=NO' in source
assert '[self.link invalidate]' in source
assert 'self.link=nil' in source
# Board renders the 144x256 RGBA framebuffer with nearest-neighbour pixel scaling.
assert 'flRender(g,_pixels)' in source
assert 'kCGImageAlphaPremultipliedLast' in source
assert 'kCGInterpolationNone' in source
assert 'CGImageRelease(image)' in source
assert 'free(_pixels)' in source
assert 'calloc((size_t)FL_W*FL_H*4,1)' in source
# Full-screen board: aspect-fill cover, correct top-down orientation in UIKit, no FLAP key.
assert 'CGFloat scale=MAX(size.width/(CGFloat)FL_W,size.height/(CGFloat)FL_H);' in source
assert 'CGContextTranslateCTM(c,ox,oy+drawH);' in source
assert 'CGContextScaleCTM(c,1.0,-1.0);' in source
assert 'CGContextDrawImage(c,CGRectMake(0,0,drawW,drawH),image);' in source
assert 'flapButton' not in source and 'flapHeight' not in source and 'RetroPanel' not in source
assert 'SPOverlayView' in source and 'return hit==self?nil:hit;' in source
assert 'constraintEqualToAnchor:self.view.leadingAnchor' in source and 'constraintEqualToAnchor:self.view.topAnchor' in source
# Flap input: touch-down anywhere on the full-screen field, with a post-death guard.
assert 'if(_closing||_entryRunning||_paused)return;' in source
assert 'if(_game.phase==FL_PHASE_OVER&&_game.stateTime<=0.45)return;' in source
assert 'flPrimaryAction(&_game)' in source
assert 'flGameValid(&temp)' in source
assert 'flGameNew(&_game,arc4random())' in source
assert 'SelectFlappy.state.v1' in source and 'SelectFlappy.best.v1' in source
assert 'if(![self.status.text isEqualToString:status])self.status.text=status;' in source
print('PASS: intro colors, display-link pacing, 120 Hz steps, full-screen upright board, touch-down field controls and cleanup.')
