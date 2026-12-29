#import <Foundation/Foundation.h>
#import <dispatch/dispatch.h>
#import "../TriggerWords.h"
#include <assert.h>
int main(void) { @autoreleasepool {
 NSArray *positive=@[@"flappy",@"flappy bird",@"flappybird",@"flappy-bird",@"flap bird",@"flap",@"флэппи",@"флэппи берд",@"флаппи",@"флаппи берд",@"флэпи",@"флэппи птица",@"птичка",@"птица",@"летающая птица",@"летающая птичка",@"pajaro flappy",@"passaro flappy",@"フラッピー",@"フラッピーバード",@"플래피",@"플래피 버드",@"像素鸟",@"笨鸟",@"فلابي",@"فلابي بيرد",@"फ्लैपी",@"फ्लैपी बर्ड",@"แฟลปปี้",
  @" ФЛЭППИ\n",@"Flappy Bird",@"FLAPPY-BIRD",@"FlappyBird",@"ФЛАППИ БЕРД",@"flappy\u0306",@"флэ\u0301ппи",@"флэппи\u0306",@"ｆｌａｐｐｙ",@"ｆｌａｐｐｙ ｂｉｒｄ",@"\u200fфлэппи\u200e",@"\u2066flappy\u2069",@"Pájaro Flappy",@"Pássaro Flappy",@"فَلابي",@"\u200fفلابي\u200e"];
 for(NSString *word in positive)assert(TriggerWord(word));
 NSArray *negative=@[@"",@"not flappy",@"flappy!",@"flappys",@"flapp",@"flappy bird game",@"F L A P P Y",@"флэппи и игра",@"птица в клетке",@"Pájaro Flappy Game",[@"a" stringByPaddingToLength:100 withString:@"a" startingAtIndex:0]];
 for(NSString *word in negative)assert(!TriggerWord(word));
 assert(!TriggerWord(nil));assert([SPSelectionScriptTemplate containsString:@"%@"]);assert(SPTriggerAliases().count>=24);
 printf("PASS: native Foundation trigger normalization (%lu aliases) and script template.\n",(unsigned long)SPTriggerAliases().count);
 } return 0; }
