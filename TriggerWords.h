#import <Foundation/Foundation.h>
// Names only. No network, telemetry or persistent storage of selected text.
static NSString *SPNormalizeWord(NSString *text) {
 if(![text isKindOfClass:NSString.class]||text.length>96)return @"";
 NSString *s=[[[text precomposedStringWithCompatibilityMapping] lowercaseStringWithLocale:[NSLocale localeWithLocaleIdentifier:@"en_US_POSIX"]] decomposedStringWithCanonicalMapping];
 static NSCharacterSet *ignored;static dispatch_once_t once;dispatch_once(&once,^{
  NSMutableCharacterSet *c=[NSMutableCharacterSet new];
  [c addCharactersInRange:NSMakeRange(0x0300,0x70)];
  [c addCharactersInRange:NSMakeRange(0x064b,0x15)];
  [c addCharactersInRange:NSMakeRange(0x2066,4)];
  [c addCharactersInString:@"\u0640\u0670\u061c\u200e\u200f\u200b"];
  ignored=[c copy];
 });
 s=[[s componentsSeparatedByCharactersInSet:ignored] componentsJoinedByString:@""];
 return [s stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceAndNewlineCharacterSet];
}
static NSSet<NSString *> *SPTriggerAliases(void) {
 static NSSet *set;static dispatch_once_t once;dispatch_once(&once,^{
  NSArray *words=@[@"flappy", @"flappy bird", @"flappybird", @"flappy-bird", @"flap bird", @"flap", @"флэппи", @"флэппи берд", @"флаппи", @"флаппи берд", @"флэпи", @"флэппи птица", @"птичка", @"птица", @"летающая птица", @"летающая птичка", @"pajaro flappy", @"passaro flappy", @"フラッピー", @"フラッピーバード", @"플래피", @"플래피 버드", @"像素鸟", @"笨鸟", @"فلابي", @"فلابي بيرد", @"फ्लैपी", @"फ्लैपी बर्ड", @"แฟลปปี้"];NSMutableSet *normalized=[NSMutableSet new];
  for(NSString *word in words)[normalized addObject:SPNormalizeWord(word)];set=[normalized copy];
 });return set;
}
static BOOL TriggerWord(NSString *text) {return [SPTriggerAliases() containsObject:SPNormalizeWord(text)];}

static NSString *const SPSelectionScriptTemplate = @"(()=>{const norm=s=>s.normalize('NFKC').toLowerCase().normalize('NFD').replace(/[\\u0300-\\u036f\\u064b-\\u065f\\u0640\\u0670\\u061c\\u200e\\u200f\\u200b\\u2066-\\u2069]/g,'').trim();const names=new Set(%@);const selection=window.getSelection();if(!selection||!selection.rangeCount)return null;const text=selection.toString();if(text.length>96||!names.has(norm(text)))return null;const range=selection.getRangeAt(0);const r=range.getBoundingClientRect();const vp=window.visualViewport;const node=range.startContainer.nodeType===1?range.startContainer:range.startContainer.parentElement;const font=node?parseFloat(getComputedStyle(node).fontSize):17;return {text:text,geometry:[r.x,r.y,r.width,r.height,vp?vp.offsetLeft:0,vp?vp.offsetTop:0,vp?vp.width:innerWidth,Number.isFinite(font)?font:17]};})()";
