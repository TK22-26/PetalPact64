#pragma once
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>

// NHFJ English story source. All script addresses are 16-bit indices in
// the original chapter. We preserve each scene offset, timing command,
// speaker change and branch. Only text codes and line breaks are changed.
// The game consumes the new codes and loads its own CI4 character tiles.
namespace hana_script {
struct Chapter { uint32_t rom; unsigned first, end, firstLetter; };
struct Row { const char* line; uint8_t cells; };
struct Page { uint16_t first, end; Row rows[3]; };
inline constexpr Chapter chapters[]={
    {0x143d30, 0, 6, 7},
    {0x143f30, 6, 27, 7},
    {0x1445d0, 27, 69, 7},
    {0x145250, 69, 89, 7},
    {0x1458f0, 89, 131, 11},
    {0x146670, 131, 148, 7},
    {0x146c00, 148, 183, 11},
    {0x147880, 183, 204, 10},
    {0x147fa0, 204, 251, 11},
    {0x148ef0, 251, 274, 7},
    {0x1496b0, 274, 287, 10},
    {0x149b10, 287, 292, 7},
    {0x149cb0, 292, 315, 7},
    {0x14a2c0, 315, 351, 7},
    {0x14acf0, 351, 371, 7},
    {0x14b280, 371, 420, 11},
    {0x14c080, 420, 443, 7},
    {0x14c7a0, 443, 487, 11},
    {0x14d620, 487, 510, 10},
    {0x14de90, 510, 560, 11},
    {0x14ef50, 560, 592, 10},
    {0x14f8f0, 592, 608, 10},
};
inline constexpr Page pages[]={
    {7, 55, {{"I'm Ryuji Kazami, 18. I play", 12}, {"hanafuda. Pretty old-school,", 14}, {"huh? I'm good at it, too!", 12}}},
    {56, 85, {{"I came to this town today to keep a", 13}, {"promise I made thirteen years ago.", 13}}},
    {86, 123, {{"I wonder what's happened", 11}, {"to her since we parted.", 11}, {"I hope she's doing well.", 11}}},
    {127, 183, {{"Was this town always so big?", 15}, {"It's been thirteen years. I can", 15}, {"barely remember my way around.", 16}}},
    {187, 239, {{"All I know is it was a meadow.", 16}, {"I've got to find it today", 15}, {"so I can see her again.", 15}}},
    {240, 252, {{"All right! Let's go!", 10}}},
    {7, 50, {{"Now, where should I start", 12}, {"looking? Hmm... What's that?", 13}}},
    {51, 58, {{"Something wrong?", 7}}},
    {72, 104, {{"Oh, um... It looks like the", 14}, {"chain came off my bike.", 13}}},
    {105, 149, {{"I was going to carry it", 12}, {"to the bike shop, but...", 12}, {"bikes are awfully heavy.", 12}}},
    {155, 194, {{"No need. I'll fix it for", 15}, {"you. There, good as new.", 15}}},
    {200, 260, {{"Oh, thank you so much!", 15}, {"Um... do you happen to", 15}, {"play hanafuda, too?", 14}}},
    {266, 305, {{"Sure. I'm pretty good", 12}, {"at it! Wait... too?", 11}}},
    {308, 361, {{"I knew it! Daddy always", 15}, {"says all kind people play", 15}, {"hanafuda. He was right!", 15}}},
    {362, 405, {{"I love hanafuda, too.", 12}, {"Would you like to play a", 12}, {"game of Koi-Koi with me?", 13}}},
    {411, 446, {{"Sure! I've been", 15}, {"itching to play.", 15}}},
    {459, 483, {{"Wow, you beat me!", 9}, {"You're really good.", 10}}},
    {486, 528, {{"Well, yeah. Oh, right! I was", 15}, {"looking for a meadow.", 13}}},
    {532, 565, {{"Can I ask you something? Is", 14}, {"there a meadow around here?", 14}}},
    {571, 616, {{"Hm? A meadow?", 10}, {"Let me think... I", 11}, {"don't know. Sorry!", 12}}},
    {620, 666, {{"Well, I have to go.", 13}, {"Thanks for playing", 13}, {"hanafuda with me. Bye!", 14}}},
    {672, 677, {{"See you.", 5}}},
    {690, 722, {{"Wow, I won! You went", 13}, {"easy on me, didn't you?", 14}}},
    {725, 768, {{"Y-yeah, sure. (Ugh, I lost? This", 16}, {"is going to be a long day.)", 14}}},
    {781, 805, {{"A tie? I wanted", 10}, {"to see who'd win.", 11}}},
    {808, 832, {{"Me too. Let's settle", 10}, {"this once and for all.", 11}}},
    {836, 844, {{"One more game!", 8}}},
    {7, 58, {{"I guess \"a meadow\" isn't", 15}, {"much to go on. Hmm... Can't", 15}, {"I remember anything else?", 15}}},
    {59, 82, {{"...Ow!", 8}}},
    {99, 131, {{"What's the matter with you?!", 14}, {"Watch where you're going!", 13}}},
    {137, 161, {{"Sorry. I was lost", 9}, {"in thought...", 8}}},
    {164, 192, {{"What's that? Do you have a", 12}, {"problem? This was your fault!", 13}}},
    {193, 234, {{"What terrible manners. My", 12}, {"own child, on the other hand,", 13}, {"is perfectly well behaved.", 12}}},
    {238, 282, {{"Don't ever turn out like him,", 12}, {"Kiri dear. I'd love to meet", 10}, {"the parents who raised him.", 11}}},
    {285, 317, {{"(What's with this lady?)", 11}, {"Like I was saying...", 8}}},
    {323, 372, {{"Eek! What now?! I've", 13}, {"had quite enough.", 12}, {"Come along, Kiri!", 11}}},
    {375, 416, {{"Um... You", 10}, {"dropped this...", 12}}},
    {422, 445, {{"What are you doing? Don't", 10}, {"pick up things like that!", 10}}},
    {451, 484, {{"\"Things like that\"?! I've been keeping", 15}, {"quiet, but now you've gone too far.", 15}}},
    {485, 518, {{"Play me at hanafuda! If I lose,", 16}, {"I'll do whatever you say!", 14}}},
    {519, 545, {{"But if I win, don't you ever", 11}, {"make fun of hanafuda again!", 12}}},
    {551, 604, {{"Very well! I accept. Kiri,", 15}, {"dear, please wait over", 14}, {"there for a moment.", 13}}},
    {607, 624, {{"I... want to play, too.", 11}}},
    {627, 664, {{"You do love hanafuda, don't you,", 15}, {"Kiri? Let's play Hana-Awase, then!", 16}}},
    {667, 679, {{"Fine by me.", 10}}},
    {695, 706, {{"I... I lost.", 9}}},
    {712, 737, {{"Wow, you're strong!", 11}, {"You even beat Mom!", 11}}},
    {743, 787, {{"My goodness, Kiri! You're speaking", 15}, {"up so clearly. You used to", 11}, {"be such a shy little thing.", 12}}},
    {793, 840, {{"Yeah, I'm going to change!", 14}, {"I'll get as strong", 11}, {"as you are! Right?", 12}}},
    {843, 887, {{"That's the spirit. Oh, while we're here,", 16}, {"there's something I'd like to ask.", 14}}},
    {888, 933, {{"Is there a meadow nearby?", 13}, {"Hmm... That's really", 11}, {"all I know about it.", 11}}},
    {939, 983, {{"That's not much to go", 12}, {"on. I know! Why don't you", 12}, {"ask at the police box?", 12}}},
    {989, 1020, {{"Good idea!", 11}, {"Thanks, ma'am.", 13}}},
    {1023, 1038, {{"Bye, mister!", 13}}},
    {1041, 1046, {{"See you!", 5}}},
    {1062, 1097, {{"I won! I must be dreaming! You", 15}, {"and Mom are both pretty weak.", 15}}},
    {1103, 1139, {{"I lost to my own Kiri? When", 16}, {"did you get so good?", 13}}},
    {1142, 1173, {{"Losing to a kid... I've", 11}, {"still got a lot to learn.", 13}}},
    {1189, 1203, {{"I... lost...", 8}}},
    {1206, 1261, {{"You promised to do as I say,", 16}, {"didn't you? Then would you", 15}, {"mind carrying my shopping?", 16}}},
    {1264, 1277, {{"Y-yes, ma'am...", 7}}},
    {1280, 1304, {{"I have so much to buy.", 11}, {"What a help you'll be!", 10}}},
    {1320, 1353, {{"We're tied. Since we couldn't settle", 15}, {"it, what would you like to do?", 13}}},
    {1359, 1389, {{"I can't leave it at a", 13}, {"tie. Let's settle this.", 14}}},
    {1405, 1432, {{"You two... You're", 10}, {"both quite good!", 10}}},
    {1438, 1478, {{"Hmm. A tie with the kid? I", 11}, {"beat his mom, but maybe", 11}, {"I'm losing my touch.", 10}}},
    {1482, 1505, {{"No, that can't be", 9}, {"right! One more game!", 11}}},
    {1521, 1556, {{"It's a draw. Since we couldn't settle", 16}, {"it, what would you like to do?", 14}}},
    {1562, 1594, {{"I can't stand ending on a draw.", 16}, {"We'd better settle this.", 13}}},
    {7, 42, {{"Everyone I meet in this town seems", 16}, {"to love hanafuda. How come?", 16}}},
    {46, 85, {{"Oh, there's the police box! Excuse", 15}, {"me, could I ask for directions?", 13}}},
    {95, 105, {{"Of course. Where to?", 10}}},
    {111, 148, {{"A meadow. I don't know which one. Oh, and", 16}, {"this was thirteen years ago. Any idea?", 16}}},
    {154, 186, {{"Hmm... That's a tough", 11}, {"one. Hang on a minute.", 12}}},
    {191, 258, {{"Here we are! A map from exactly", 15}, {"thirteen years ago. But there", 15}, {"were meadows everywhere.", 13}}},
    {259, 282, {{"This town was a lot less", 12}, {"built up back then.", 10}}},
    {285, 337, {{"(I guess that doesn't narrow", 15}, {"it down.) Could I have a copy of", 16}, {"the map? I'll take it from here.", 15}}},
    {340, 380, {{"Our copier's broken. I", 14}, {"know! How about this?", 14}}},
    {381, 414, {{"Beat me at Koi-Koi and", 15}, {"the map is yours. Deal?", 15}}},
    {417, 444, {{"You'll really give it to me?", 11}, {"I'm pretty good, you know.", 11}}},
    {457, 492, {{"What?! Nobody beats me!", 14}, {"You must be a criminal!", 14}}},
    {498, 535, {{"What's with this guy? He's changed", 15}, {"completely. So much for the map.", 13}}},
    {538, 551, {{"You there! Don't move!", 11}}},
    {557, 581, {{"Uh-oh. This looks", 10}, {"bad. Time to run!", 9}}},
    {594, 643, {{"See? I'm good, aren't I? I'm in a", 14}, {"great mood today. How about", 13}, {"a whole day of hanafuda?", 12}}},
    {649, 705, {{"What?! I don't have time", 13}, {"for... Um, could you please", 13}, {"stop pointing that at me?", 13}}},
    {718, 753, {{"A tie against me? You must", 16}, {"play a lot of hanafuda.", 16}}},
    {757, 784, {{"But I can't hand over", 12}, {"the map for a draw.", 12}}},
    {787, 838, {{"Fair enough. The deal was", 15}, {"that I had to win. How", 14}, {"about another round?", 14}}},
    {11, 50, {{"Whew... What was that guy's problem?", 16}, {"After all that, I didn't even get the map.", 16}}},
    {54, 119, {{"Wait, that sound... That's it!", 15}, {"I heard water back then.", 14}, {"Was there a river nearby?", 14}}},
    {133, 182, {{"Hey, you! What's all that", 15}, {"shouting about? I'm", 14}, {"busy, so keep it down!", 14}}},
    {201, 246, {{"Yayoi, lend me some", 10}, {"money! I just saw the", 11}, {"cutest outfit. Please!", 12}}},
    {249, 282, {{"I don't know, sis. You", 14}, {"never pay me back.", 14}}},
    {285, 312, {{"Please! This is the very last time, I", 13}, {"promise! Pretty please?", 9}}},
    {320, 337, {{"Hey! What are you staring at?", 15}}},
    {343, 377, {{"Nothing. I was just", 15}, {"thinking. I wasn't staring.", 16}}},
    {380, 404, {{"That's right, sis. You", 11}, {"don't have to yell.", 10}}},
    {407, 439, {{"I'm desperate here! How about", 16}, {"you lend me the money?", 13}}},
    {443, 489, {{"I know! Let's play", 12}, {"Oicho-Kabu. If I win,", 14}, {"you lend me some cash.", 14}}},
    {495, 517, {{"Sure. All I have to", 10}, {"do is win, right?", 9}}},
    {520, 527, {{"Is this wise?", 7}}},
    {559, 575, {{"I... lost...", 10}}},
    {578, 601, {{"You beat us. I never thought", 12}, {"we'd both lose, sis.", 8}}},
    {607, 639, {{"No way! This can't be right.", 13}, {"One more game! Come on!", 12}}},
    {642, 692, {{"Calm down, sis. We", 13}, {"lost. I'm sorry we", 12}, {"kept you so long.", 12}}},
    {695, 719, {{"Wait! I said one", 11}, {"more game!", 10}}},
    {722, 758, {{"Give it up, sis. Quick, get", 13}, {"out of here while you can!", 14}}},
    {764, 793, {{"Right, thanks. (Her little", 12}, {"sister must have it rough.)", 12}}},
    {825, 871, {{"All right, you lost.", 13}, {"Pay up! Here, Yayoi,", 13}, {"take your share.", 12}}},
    {874, 903, {{"Oh, really? Thanks,", 12}, {"I'll take it!", 9}}},
    {906, 947, {{"Hey! My wallet! They", 12}, {"took everything...", 12}}},
    {979, 1023, {{"All right, you lost.", 12}, {"Pay up! That goes", 12}, {"for you too, Yayoi.", 12}}},
    {1033, 1054, {{"What? That was", 8}, {"the deal? No fair!", 8}}},
    {1057, 1114, {{"Will this be enough? Hey,", 13}, {"don't take my wallet!", 12}, {"She took everything...", 12}}},
    {1146, 1187, {{"Yes! I came first!", 16}, {"Give it up now, sis.", 16}}},
    {1190, 1230, {{"I came last?! You can't be happy", 12}, {"coming in second either, right?", 12}}},
    {1233, 1238, {{"That's true.", 5}}},
    {1241, 1273, {{"Then it's settled! Come", 10}, {"on, Yayoi. One more game!", 10}}},
    {1305, 1356, {{"A tie with me? You're pretty", 16}, {"good. I'd like a clear", 13}, {"winner. What do you say?", 14}}},
    {1359, 1374, {{"All right! You're on!", 13}}},
    {1380, 1416, {{"(Whew! I lost, but she hasn't", 15}, {"noticed. I'll just keep quiet.)", 16}}},
    {1448, 1490, {{"Sis, you lost to", 11}, {"both of us. Forget", 12}, {"about the money.", 11}}},
    {1496, 1521, {{"I'm not really a", 11}, {"fan of draws.", 11}}},
    {1524, 1550, {{"R-right. Then", 9}, {"let's play again!", 9}}},
    {1556, 1564, {{"Oh, all right...", 8}}},
    {1596, 1631, {{"A three-way tie?! I guess you", 15}, {"won't lend me the money, then?", 15}}},
    {1634, 1649, {{"Right. Not for a draw.", 13}}},
    {1655, 1680, {{"I'm not really a", 11}, {"fan of draws.", 11}}},
    {1686, 1705, {{"Exactly! That's why", 8}, {"we're playing again!", 8}}},
    {1711, 1719, {{"Oh, all right...", 8}}},
    {7, 49, {{"At this rate, I'll never", 14}, {"get to the place we", 12}, {"promised to meet.", 12}}},
    {50, 102, {{"Come to think of it, I haven't", 13}, {"had lunch. I'm a little", 11}, {"tired, too. I'll take a break.", 13}}},
    {116, 157, {{"Welcome! Today's special", 13}, {"is the Boar, Deer", 10}, {"and Butterfly combo!", 12}}},
    {163, 169, {{"Huh?!", 4}}},
    {175, 217, {{"You look like a hanafuda", 12}, {"fan. How about a game", 11}, {"of Koi-Koi with me?", 11}}},
    {220, 249, {{"Aren't you working? And", 12}, {"I'd kind of like to eat...", 12}}},
    {252, 298, {{"Oh, it's fine! Someone", 12}, {"else can cover for me. I'm", 13}, {"stepping out for a bit!", 13}}},
    {311, 353, {{"What?! I lost? I can't", 12}, {"believe it! How", 10}, {"did that happen?", 10}}},
    {354, 397, {{"Oh, the manager's calling", 16}, {"me! Gotta go. Bye!", 14}}},
    {400, 455, {{"Well, she was quite a handful. I'd", 14}, {"better get serious about finding", 15}, {"that meadow or it'll be tomorrow!", 15}}},
    {468, 509, {{"I won! Oh, I forgot to", 10}, {"tell you. The loser does", 12}, {"whatever the winner says.", 13}}},
    {510, 525, {{"So spend the rest of the day with me!", 15}}},
    {528, 559, {{"Hey, I never agreed to that!", 13}, {"I've gotta get out of here.", 13}}},
    {562, 598, {{"You're not getting away! I'm", 15}, {"famous for being persistent.", 16}}},
    {601, 635, {{"Whoa, wait a second!", 12}, {"What about your job?", 12}}},
    {648, 686, {{"What, a tie? No way!", 16}, {"Let's play again!", 15}}},
    {689, 704, {{"Sure. Let's settle it.", 13}}},
    {11, 47, {{"Hey, there's an observation deck", 16}, {"over there. I'll go take a look.", 15}}},
    {68, 105, {{"Hey, old man! You bumped my shoulder.", 16}, {"Aren't you going to apologize?", 14}}},
    {106, 163, {{"What's wrong? Scared?", 16}, {"I'll tell you what.", 14}, {"Let's play Oicho-Kabu!", 15}}},
    {167, 212, {{"If you beat me, I'll forget", 14}, {"you ever bumped into", 12}, {"me. What do you say?", 11}}},
    {215, 278, {{"I-I'm sorry... I've never", 15}, {"played Oicho-Kabu", 13}, {"before. I'm sorry...", 13}}},
    {284, 328, {{"What?! Then you'll just", 12}, {"have to make it up to me", 12}, {"some other way, old man!", 12}}},
    {331, 349, {{"B-but...", 12}}},
    {364, 391, {{"Hold it! I'll", 11}, {"take you on!", 11}}},
    {397, 432, {{"Oh, gonna help him out? Then we'll", 15}, {"play three-player Oicho-Kabu!", 13}}},
    {435, 442, {{"Bring it on!", 7}}},
    {474, 520, {{"I'm sorry! I was the one", 14}, {"who picked a fight.", 13}, {"Please forgive me!", 13}}},
    {523, 576, {{"...Well, I'm sorry I bumped", 13}, {"into you, too. You", 10}, {"can stop bowing now.", 12}}},
    {579, 631, {{"Thanks. You're really something,", 16}, {"mister! I'll be on my way,", 13}, {"then. No hard feelings.", 12}}},
    {649, 698, {{"Thank you so much. I", 13}, {"don't know how to repay", 14}, {"you. I'll be going, too.", 14}}},
    {709, 745, {{"Ah, it feels good to do a good deed.", 16}, {"Now, off to that observation deck!", 15}}},
    {777, 830, {{"Ha ha ha! First place is", 15}, {"mine! Now it's time for", 14}, {"both of you to pay up.", 14}}},
    {833, 850, {{"Helping people sure isn't easy...", 13}}},
    {853, 871, {{"I'm sorry, I'm so sor...", 12}}},
    {903, 946, {{"Oh my! My very first time", 13}, {"playing Oicho-Kabu, and", 13}, {"I won. Sorry, you two!", 11}}},
    {947, 956, {{"Well, goodbye!", 9}}},
    {974, 1011, {{"How could I lose?", 14}, {"Wh-what did I do wrong?", 16}}},
    {1014, 1048, {{"No way... I lost to a", 10}, {"complete beginner...", 11}}},
    {1080, 1124, {{"What, we tied? That doesn't", 13}, {"sit right with me. Let's", 12}, {"play another round.", 11}}},
    {1130, 1141, {{"(Whew, I'm saved!)", 9}}},
    {1144, 1152, {{"Let's settle this.", 8}}},
    {1184, 1236, {{"We did it! We beat that", 15}, {"thug! I guess I can do", 14}, {"it if I put my mind to it.", 15}}},
    {1242, 1266, {{"Still, a tie", 10}, {"with this guy...", 11}}},
    {1269, 1317, {{"Hey! You two aren't happy", 14}, {"with a draw, are you? Let's", 14}, {"settle this properly.", 12}}},
    {1323, 1343, {{"Y-you're quite right...", 12}}},
    {1375, 1417, {{"All three of us got the same", 12}, {"score? What a lousy ending.", 12}, {"Come on, one more game!", 10}}},
    {1423, 1443, {{"Y-you're quite right...", 14}}},
    {1446, 1454, {{"Let's settle this.", 8}}},
    {1486, 1531, {{"What, a tie with the old man?", 12}, {"That doesn't sit right with", 12}, {"me. Let's play another round.", 13}}},
    {1537, 1557, {{"Y-you're quite right...", 14}}},
    {1560, 1591, {{"I came last... How", 10}, {"is that possible?", 10}}},
    {10, 57, {{"What a view! Now, where's", 15}, {"that river? Oh, there it is!", 16}}},
    {58, 99, {{"Is there a meadow nearby?", 15}, {"Hmm... I don't see one.", 12}}},
    {110, 162, {{"Looking for something?", 15}, {"I'm a guide here, so I can", 15}, {"answer most questions.", 14}}},
    {168, 217, {{"Really? Is there a meadow", 14}, {"near that river? There was", 14}, {"one thirteen years ago.", 13}}},
    {223, 256, {{"Hmm... A meadow? Someone else", 14}, {"just asked me the same thing.", 14}}},
    {257, 291, {{"That temple over there reminded her", 15}, {"of something. Something about a sound.", 16}}},
    {297, 362, {{"The temple! That's right, I heard", 16}, {"bells back then! The meadow", 14}, {"must be near there. Thank you!", 16}}},
    {366, 386, {{"Could the girl with the", 9}, {"hanafuda cards be there?", 10}}},
    {392, 432, {{"Hanafuda? Did you just say", 14}, {"hanafuda? You did, didn't you?", 15}}},
    {433, 485, {{"I just can't resist when I", 15}, {"hear that word. Please play", 16}, {"a game of Koi-Koi with me!", 15}}},
    {491, 500, {{"Huh...?", 5}}},
    {513, 560, {{"I lost. Maybe I'm just a", 13}, {"fan after all. That's a", 13}, {"little disappointing.", 13}}},
    {566, 593, {{"Don't say that. It's", 11}, {"enough that you love it!", 13}}},
    {594, 613, {{"Well, I'm in a hurry, so I'll be going.", 15}}},
    {619, 661, {{"Sorry to have kept", 13}, {"you. We hope you'll", 12}, {"visit us again!", 11}}},
    {674, 712, {{"Yes! I'm more than", 11}, {"just a fan. I've", 10}, {"got the skills, too!", 11}}},
    {715, 728, {{"Hmm... I lost.", 11}}},
    {731, 785, {{"Would you watch tonight's meteor", 16}, {"shower with me up here? Wait", 16}, {"until my shift ends, okay?", 14}}},
    {788, 802, {{"...How did we get to that?", 10}}},
    {815, 869, {{"Yes! At least I've kept my", 15}, {"pride as a hanafuda fan.", 15}, {"But a match needs a winner.", 16}}},
    {872, 908, {{"You're right. Let's settle it.", 15}, {"Another round of Koi-Koi!", 14}}},
    {11, 50, {{"Whew! I made it to the temple. What a", 16}, {"crowd! Is today the summer festival?", 16}}},
    {51, 103, {{"That place should be nearby.", 16}, {"I'll never find it in this", 14}, {"crowd. Maybe I'll ask someone.", 16}}},
    {108, 145, {{"Excuse me, I think there's a meadow", 16}, {"around here. Do you know where it is?", 16}}},
    {155, 187, {{"Shut up! Go away!", 13}, {"I'm in a lousy mood!", 14}}},
    {205, 230, {{"How cold, Osamu. So that's", 11}, {"what you're really like.", 11}}},
    {240, 256, {{"You... came back?!", 14}}},
    {273, 323, {{"Hey, you want to know where the", 15}, {"meadow is, right? I could give", 15}, {"you a little personal tour.", 14}}},
    {326, 380, {{"Wait, I thought you came back", 12}, {"for... Hey! You and me, hanafuda!", 13}, {"The winner gets the girl!", 10}}},
    {383, 410, {{"I have no idea what's going on,", 12}, {"but I won't lose at hanafuda!", 12}}},
    {413, 464, {{"Then it's settled. You're playing", 14}, {"too! We'll play Hana-Awase, and", 14}, {"I'll show you who deserves you!", 13}}},
    {496, 530, {{"You beat me. Go on, take", 14}, {"her and get out of here!", 15}}},
    {533, 572, {{"Osamu, I've thought a lot since we", 15}, {"split up. After our game, I'm sure.", 15}}},
    {573, 622, {{"You're the one who cares", 13}, {"about me most. I'm never", 13}, {"leaving you again.", 10}}},
    {631, 647, {{"Is that what you really want?", 12}}},
    {650, 666, {{"Um... So what am I supposed to do?", 14}}},
    {675, 718, {{"Oh, right! I forgot", 11}, {"about that meadow. We", 12}, {"don't know where it is.", 12}}},
    {719, 761, {{"But if it's near", 12}, {"here, the head", 11}, {"priest might know.", 13}}},
    {767, 787, {{"Got it. I wish you", 9}, {"two all the best!", 8}}},
    {819, 859, {{"There! I won! Do you", 15}, {"think better of me now?", 16}}},
    {865, 886, {{"Hmph! That's", 9}, {"not enough!", 9}}},
    {892, 910, {{"Why? What did I do wrong?!", 16}}},
    {916, 934, {{"You're weak, too. What a disappointment.", 16}}},
    {937, 948, {{"I lost, fair and square.", 9}}},
    {980, 1016, {{"You're both so weak! Neither", 15}, {"of you is good enough for me.", 16}}},
    {1019, 1042, {{"I lost... Do whatever", 11}, {"you want!", 7}}},
    {1045, 1056, {{"I lost, fair and square.", 9}}},
    {1088, 1128, {{"There! I won! Do you", 15}, {"think better of me now?", 16}}},
    {1134, 1155, {{"Hmph! That's", 9}, {"not enough!", 9}}},
    {1158, 1201, {{"Why? What did I", 11}, {"do wrong?! This", 11}, {"is all your fault!", 12}}},
    {1204, 1225, {{"I had nothing to do with", 10}, {"it! That's so unfair.", 8}}},
    {1257, 1293, {{"You're both so weak! Neither", 15}, {"of you is good enough for me.", 16}}},
    {1296, 1319, {{"I lost... Do whatever", 11}, {"you want!", 7}}},
    {1322, 1344, {{"Not good enough? What's", 10}, {"this got to do with me?", 9}}},
    {1376, 1418, {{"You and I are tied for", 11}, {"first. Nothing's settled", 12}, {"yet. Let's play again!", 11}}},
    {1421, 1453, {{"A draw, huh? All right. Let's", 15}, {"settle this properly.", 12}}},
    {1456, 1489, {{"Two men fighting over me...", 12}, {"I could get used to this!", 11}}},
    {1521, 1561, {{"This guy and I tied for", 11}, {"first. Osamu, you came", 11}, {"last, so I'm going with him.", 12}}},
    {1564, 1607, {{"Don't go! I won't accept", 11}, {"a tie between you two!", 11}, {"Please play one more game!", 13}}},
    {1610, 1661, {{"Sure, let's play!", 13}, {"(What would happen", 14}, {"to me if I said no?)", 14}}},
    {1693, 1727, {{"All three of us tied? That", 15}, {"won't do. Let's play again!", 14}}},
    {1730, 1743, {{"Now I'm fired up!", 11}}},
    {1746, 1756, {{"I won't lose either!", 10}}},
    {1759, 1792, {{"Two men fighting over me...", 12}, {"I could get used to this!", 11}}},
    {1824, 1851, {{"You and I tied for first.", 12}, {"What do we do now?", 10}}},
    {1857, 1892, {{"No good. I won't go with", 15}, {"anyone who can't beat me.", 15}}},
    {1898, 1937, {{"Then one more game! I'll play as many", 16}, {"times as it takes to win you over!", 16}}},
    {1940, 1952, {{"I've... had enough.", 8}}},
    {7, 34, {{"Is it that late already? I'd", 11}, {"better get to our meeting place!", 13}}},
    {35, 73, {{"Oh, could that man over", 13}, {"there be the head priest?", 15}}},
    {88, 122, {{"Excuse me, are you the head", 15}, {"priest? I'm Ryuji Kazami.", 14}}},
    {123, 157, {{"Could you tell me where to find a meadow", 16}, {"around here? Do you know the one?", 15}}},
    {160, 206, {{"Ho ho ho! So you'd like to", 12}, {"play hanafuda with me that", 13}, {"badly? Very well, I'll play.", 13}}},
    {212, 257, {{"No! I asked if you", 12}, {"could tell me where", 12}, {"the meadow is!", 11}}},
    {260, 292, {{"Ho ho ho! Will Koi-Koi", 14}, {"do? Let's begin.", 13}}},
    {295, 352, {{"I said no! Oh, what's", 13}, {"the use? He's already", 13}, {"setting up the cards...", 14}}},
    {365, 383, {{"Ho ho ho! You beat me, young man.", 16}}},
    {386, 422, {{"Whew! Finally. Now, what", 12}, {"I wanted to ask was...", 12}}},
    {425, 457, {{"I know, I know. The meadow,", 13}, {"right? I knew all along.", 12}}},
    {461, 510, {{"I felt that if you couldn't", 14}, {"beat me, true happiness", 13}, {"might elude you. Forgive me.", 14}}},
    {514, 571, {{"You'll find the meadow just", 16}, {"beyond this temple. Go on,", 15}, {"now. She's waiting for you.", 16}}},
    {577, 628, {{"Really? Thank", 13}, {"you so much!", 12}, {"I'm on my way!", 13}}},
    {631, 651, {{"Ho ho ho! Good luck, young man!", 16}}},
    {664, 708, {{"Ho ho ho! I win! You've", 12}, {"still got a long", 10}, {"way to go. Ho ho ho!", 12}}},
    {709, 741, {{"Your training begins today! You're", 14}, {"staying here until you beat me!", 13}}},
    {744, 789, {{"Wait! I have to", 13}, {"go! Please,", 12}, {"let me go!", 12}}},
    {792, 824, {{"\"Please,\" you say? That's", 14}, {"the spirit. Very good!", 13}}},
    {827, 852, {{"Does he only hear what", 12}, {"he wants to hear?", 10}}},
    {865, 916, {{"Ho ho ho! A tie? You've still got", 16}, {"a long way to go. I can't tell", 14}, {"you where the meadow is yet.", 15}}},
    {922, 967, {{"Wait, you heard me", 12}, {"all along?! Then", 11}, {"please just tell me!", 13}}},
    {970, 985, {{"Ho ho ho! Whatever do you mean?", 13}}},
    {10, 56, {{"Whew... I made it. Where", 14}, {"is she? Is that her?", 13}}},
    {61, 88, {{"...Karin? Karin Otori?", 11}}},
    {94, 149, {{"Ryuji? It really is", 11}, {"you... We're finally", 11}, {"together again.", 10}}},
    {155, 213, {{"You came. You remembered, even", 15}, {"after thirteen years. I've", 14}, {"wanted to see you for so long.", 15}}},
    {216, 224, {{"Me too.", 6}}},
    {228, 287, {{"A lot happened after that day. There", 16}, {"was so much pain and sadness.", 15}, {"Sometimes I thought I couldn't go on.", 16}}},
    {291, 334, {{"But I think the promise", 12}, {"we made that day is what", 13}, {"kept me going all this time.", 14}}},
    {338, 396, {{"Look, it's the hanafuda card", 16}, {"you gave me. Every time I", 16}, {"looked at it, I thought of you.", 16}}},
    {397, 448, {{"I've waited so long for the day", 14}, {"I could put this card back in", 14}, {"your hand. And now, at last...", 13}}},
    {451, 465, {{"Yes. We're together at last.", 12}}},
    {469, 499, {{"Now that these cards are back", 12}, {"together, maybe you and I...", 11}}},
    {505, 516, {{"Ryuji...", 7}}},
    {522, 547, {{"Oh, look! A shooting star!", 16}}},
    {7, 43, {{"My name is Karin Otori. I'm eighteen,", 16}, {"and I'm good at hanafuda.", 13}}},
    {44, 69, {{"I'm back in the town where", 11}, {"I lived thirteen years ago.", 11}}},
    {70, 101, {{"I made a promise to a boy. We'd watch", 14}, {"the meteor shower together again.", 14}}},
    {105, 146, {{"Today's the day, but it looks like", 16}, {"this town has changed quite a bit...", 16}}},
    {150, 200, {{"Still, I'll keep looking so I can", 15}, {"see him again. He's always", 13}, {"had a place in my heart...", 12}}},
    {7, 30, {{"I'd better hurry and", 11}, {"find that meadow.", 9}}},
    {31, 57, {{"Oh! Is something wrong?", 15}}},
    {71, 129, {{"I've got a flat tire... I'm", 16}, {"taking my bike to the shop,", 16}, {"but it's awfully heavy.", 16}}},
    {135, 144, {{"Let me help you.", 7}}},
    {145, 170, {{"It won't take long if", 12}, {"we carry it together.", 12}}},
    {173, 187, {{"B-but...", 8}}},
    {193, 214, {{"It's fine. We all need a", 9}, {"little help sometimes.", 9}}},
    {220, 270, {{"Wow, thank you! Someone else", 15}, {"was kind enough to fix my", 14}, {"chain just a little while ago.", 15}}},
    {271, 308, {{"He was so nice! He even played", 16}, {"a game of Koi-Koi with me.", 16}}},
    {309, 335, {{"I know! Would you like to", 11}, {"play Koi-Koi with me, too?", 12}}},
    {341, 378, {{"I suppose so, but let's take", 16}, {"care of your bike first.", 16}}},
    {381, 408, {{"Then it's settled! I", 11}, {"won't go easy on you!", 11}}},
    {421, 454, {{"Wow, you beat me! You're", 13}, {"really good at hanafuda!", 13}}},
    {457, 463, {{"You think so?", 6}}},
    {467, 488, {{"By the way, where's", 11}, {"the bike shop?", 9}}},
    {491, 541, {{"Um, now that I think about", 14}, {"it... We're right outside my", 14}, {"house! I'll have Daddy fix it.", 14}}},
    {547, 560, {{"...", 5}}},
    {563, 613, {{"I'm so sorry! But", 13}, {"I had fun playing", 13}, {"hanafuda with you. Bye!", 16}}},
    {616, 635, {{"Oh, um... Goodbye...", 11}}},
    {648, 680, {{"Wow, I won! Did you", 14}, {"go easy on me?", 13}}},
    {683, 709, {{"W-well, that's", 10}, {"not exactly...", 9}}},
    {722, 746, {{"A tie? I wanted", 10}, {"to see who'd win.", 11}}},
    {749, 769, {{"Me too. Let's play again!", 16}}},
    {7, 55, {{"Hmm... Where am I? It", 13}, {"was all so long ago.", 13}, {"It's hard to remember.", 14}}},
    {56, 76, {{"...Eek!", 7}}},
    {93, 130, {{"Ow, ow, ow! Young lady, do you", 14}, {"ever look where you're going?", 15}}},
    {131, 168, {{"Bumping into people twice in one day!", 16}, {"What a day this is turning out to be!", 16}}},
    {174, 197, {{"I'm sorry. I was", 11}, {"miles away.", 9}}},
    {200, 225, {{"Mom! I want to play", 11}, {"hanafuda with her.", 11}}},
    {231, 272, {{"Oh, Kiri, you and your", 12}, {"hanafuda! Would you like", 12}, {"to play Hana-Awase again?", 13}}},
    {276, 311, {{"I'm hardly eager to play against someone", 16}, {"like her. But if that's what you want, dear...", 16}}},
    {314, 338, {{"Um, I'm in a bit of a hurry...", 16}}},
    {341, 383, {{"Then we'll play Hana-Awase!", 14}, {"Kiri dear, don't", 9}, {"you go easy on her!", 10}}},
    {389, 402, {{"I won't lose!", 11}}},
    {418, 429, {{"I... I lost.", 9}}},
    {432, 446, {{"Wow, you're good!", 12}}},
    {449, 494, {{"Thank you. Oh, there's", 15}, {"something I wanted to ask you.", 16}}},
    {495, 546, {{"Is there a meadow around", 15}, {"here? Um... That's", 12}, {"all I know about it.", 12}}},
    {549, 589, {{"That's not much to go on...", 11}, {"Wait, someone just asked me", 11}, {"that very same question!", 10}}},
    {590, 614, {{"I suggested asking", 12}, {"at the police box.", 11}}},
    {620, 674, {{"Really? (Could it", 13}, {"have been him?)", 13}, {"Thank you so much!", 13}}},
    {677, 692, {{"Bye, miss!", 13}}},
    {698, 710, {{"See you! Bye!", 10}}},
    {726, 741, {{"I... lost...", 9}}},
    {744, 800, {{"I can find a use for even", 16}, {"someone like you. How about", 16}, {"carrying my shopping?", 16}}},
    {803, 835, {{"But there's somewhere", 13}, {"I need to go...", 10}}},
    {841, 876, {{"That can wait. Come along!", 14}, {"We're going shopping.", 13}}},
    {892, 927, {{"I won! I must be dreaming! You", 15}, {"and Mom are both pretty weak.", 15}}},
    {933, 960, {{"You're growing up so fast,", 12}, {"Kiri. I'm so proud of you!", 12}}},
    {963, 991, {{"I lost to a child. I still", 11}, {"have a lot to learn...", 10}}},
    {1007, 1037, {{"I won't stand for a tie with", 13}, {"someone like you! One more game!", 14}}},
    {1040, 1066, {{"I'm in a hurry, but I suppose", 11}, {"I have time for one more.", 10}}},
    {1072, 1083, {{"Hooray! Another game!", 11}}},
    {1099, 1123, {{"We tied! What", 9}, {"happened, Mom?", 10}}},
    {1126, 1153, {{"You two... You're", 10}, {"both quite good!", 10}}},
    {1156, 1206, {{"Hmm, a tie with that little", 12}, {"boy. I'm in a hurry, but I do", 12}, {"want a winner... One more game!", 14}}},
    {1222, 1232, {{"We all tied!", 10}}},
    {1235, 1265, {{"I won't stand for a tie with", 13}, {"someone like you! One more game!", 14}}},
    {1268, 1294, {{"I'm in a hurry, but I suppose", 11}, {"I have time for one more.", 10}}},
    {7, 37, {{"Phew! Why does everyone in this", 14}, {"town love hanafuda so much?", 13}}},
    {41, 79, {{"There's the police box!", 11}, {"Maybe they can tell me", 11}, {"where that meadow is.", 10}}},
    {84, 106, {{"Excuse me, could you", 10}, {"give me directions?", 9}}},
    {116, 126, {{"Of course. Where to?", 10}}},
    {132, 178, {{"There was a meadow here", 12}, {"thirteen years ago. Could you", 14}, {"find out if it's still there?", 14}}},
    {184, 232, {{"A meadow from thirteen years", 12}, {"ago...? A young man just came in", 12}, {"asking about the very same thing.", 14}}},
    {238, 272, {{"Really? (Could it", 13}, {"really be him...?)", 12}}},
    {275, 324, {{"Just thinking about", 12}, {"it makes me... Wait, do", 13}, {"you know that man?", 12}}},
    {330, 340, {{"Well, um...", 6}}},
    {346, 382, {{"Perfect timing, then! Play me at", 15}, {"Koi-Koi! I'm going to win this time!", 16}}},
    {395, 427, {{"What?! I lost again! You're", 14}, {"in cahoots with that man!", 13}}},
    {433, 471, {{"Wh-what...? This policeman's", 15}, {"like a different person!", 14}}},
    {474, 482, {{"Don't move!", 8}}},
    {488, 493, {{"Aaaah!", 5}}},
    {506, 537, {{"See? I'm good, aren't I? Winning", 14}, {"has really lifted my spirits.", 12}}},
    {538, 577, {{"So how about a whole day of", 16}, {"hanafuda? Come on, let's play!", 16}}},
    {580, 595, {{"How did I get into this...?", 11}}},
    {608, 643, {{"A tie against me? You must", 16}, {"play a lot of hanafuda.", 16}}},
    {644, 679, {{"But I've made up my mind to", 14}, {"win. All right, one more game!", 14}}},
    {685, 708, {{"Um... Could you give me directions...?", 13}}},
    {11, 43, {{"What on earth was that about? I", 14}, {"didn't get any directions after all.", 15}}},
    {47, 100, {{"Oh, that sound... A river?", 13}, {"That's it! I'm sure there was", 14}, {"a river near the meadow!", 12}}},
    {114, 163, {{"Hey, you! What's all that", 15}, {"shouting about? I'm", 14}, {"busy, so keep it down!", 14}}},
    {182, 234, {{"Yayoi, lend me some money.", 14}, {"That guy wouldn't lend me", 14}, {"any, but you will, right?", 14}}},
    {237, 255, {{"Oh, give it a rest already!", 16}}},
    {258, 293, {{"Please! This really, truly is", 14}, {"the last time. Pretty please?", 14}}},
    {297, 314, {{"Hey! What are you staring at?", 15}}},
    {320, 335, {{"N-nothing...", 9}}},
    {338, 370, {{"I'm desperate here! How about", 16}, {"you lend me the money?", 13}}},
    {374, 420, {{"I know! Let's play", 12}, {"Oicho-Kabu. If I win,", 14}, {"you lend me some cash.", 14}}},
    {423, 436, {{"Uh... okay...", 7}}},
    {439, 454, {{"I feel like I've seen this before.", 15}}},
    {486, 502, {{"I... lost...", 10}}},
    {505, 528, {{"You beat us. I never thought", 12}, {"we'd both lose, sis.", 8}}},
    {531, 543, {{"I lost again...", 8}}},
    {546, 590, {{"Losing twice in a row", 12}, {"really got her down. I'm", 12}, {"sorry we kept you so long.", 14}}},
    {596, 627, {{"Don't worry about", 12}, {"it. Goodbye, then!", 12}}},
    {659, 703, {{"All right, you lost.", 12}, {"Pay up! That goes", 12}, {"for you too, Yayoi.", 12}}},
    {713, 734, {{"What? That was", 8}, {"the deal? No fair!", 8}}},
    {737, 770, {{"Oh... I've barely got enough", 12}, {"left for the train...", 10}}},
    {802, 848, {{"All right, you lost.", 13}, {"Pay up! Here, Yayoi,", 13}, {"take your share.", 12}}},
    {851, 880, {{"Oh, I really shouldn't...", 11}, {"Well, thank you!", 8}}},
    {883, 916, {{"Oh... I've barely got enough", 12}, {"left for the train...", 10}}},
    {948, 989, {{"Yes! I came first!", 16}, {"Give it up now, sis.", 16}}},
    {992, 1028, {{"I came last?! You can't be happy", 12}, {"coming in second either, right?", 12}}},
    {1031, 1049, {{"I suppose so, but...", 12}}},
    {1052, 1080, {{"Then it's settled! Come", 10}, {"on, Yayoi. One more game!", 10}}},
    {1086, 1094, {{"Oh, all right...", 8}}},
    {1097, 1110, {{"...", 5}}},
    {1142, 1191, {{"(I was going to clean them", 15}, {"both out. Now all I get is", 14}, {"Yayoi's money!) One more game!", 16}}},
    {1197, 1217, {{"I'd really like to get going...", 16}}},
    {1220, 1269, {{"You barely know us, after", 14}, {"all. I can lend you the", 13}, {"money myself. Right, Sis?", 14}}},
    {1275, 1286, {{"No! Play me again!", 9}}},
    {1289, 1302, {{"...", 5}}},
    {1334, 1366, {{"Since you lost, Sis, shall we", 14}, {"just call the whole thing off?", 15}}},
    {1372, 1388, {{"Fine by me. I'm in a hurry too.", 14}}},
    {1394, 1424, {{"No! I won't settle for a tie! We're", 14}, {"playing until somebody wins!", 13}}},
    {1430, 1438, {{"Oh, all right...", 8}}},
    {1444, 1457, {{"...", 5}}},
    {1489, 1521, {{"A three-way tie? I guess neither", 14}, {"of you will lend me any money now.", 13}}},
    {1524, 1539, {{"Well, we did tie.", 13}}},
    {1542, 1571, {{"In that case, I'll be on", 10}, {"my way. I'm in a hurry...", 10}}},
    {1577, 1601, {{"Don't think you can get away", 11}, {"that easily! One more game!", 10}}},
    {1607, 1620, {{"...", 5}}},
    {1652, 1668, {{"A tie with Yayoi, huh...", 12}}},
    {1671, 1711, {{"That lets me off the", 12}, {"hook. I'll leave the", 11}, {"loan to you, miss!", 11}}},
    {1714, 1728, {{"W-wait a minute...", 8}}},
    {1731, 1774, {{"(A little extra cash never", 12}, {"hurts.) Oh no, Yayoi.", 10}, {"We're playing again.", 10}}},
    {1780, 1788, {{"Oh, all right...", 8}}},
    {7, 47, {{"At this rate, I'll", 12}, {"never make it to", 12}, {"our meeting place.", 12}}},
    {48, 108, {{"Come to think of it, I skipped", 16}, {"lunch. I'm tired, too. Maybe", 15}, {"I'll take a little break.", 14}}},
    {122, 163, {{"Welcome! Our Boar, Deer", 12}, {"and Butterflies combo", 12}, {"is on special today!", 11}}},
    {169, 185, {{"What on earth is that?", 10}}},
    {191, 236, {{"You look like a hanafuda", 14}, {"fan. How about", 10}, {"a game with me?", 11}}},
    {239, 268, {{"Um, I just came in for", 11}, {"something to eat...", 9}}},
    {271, 308, {{"Beat me and lunch is on the", 16}, {"house! Let's play Koi-Koi!", 16}}},
    {311, 323, {{"Oh, not again...", 8}}},
    {336, 389, {{"Aw, I lost! A promise is", 15}, {"a promise. My treat!", 14}, {"Order anything you like.", 16}}},
    {392, 402, {{"Are you sure?", 10}}},
    {408, 447, {{"Of course! As for my personal", 14}, {"recommendation... it has to be...", 14}}},
    {451, 503, {{"The boar burger, deer fries and", 15}, {"butterfly juice combo! Oh, and the", 15}, {"moon-viewing soup is good too.", 14}}},
    {509, 522, {{"...", 5}}},
    {528, 582, {{"I made up all the recipes", 13}, {"myself. They're pretty good,", 15}, {"honestly! I'll go get your order.", 16}}},
    {585, 604, {{"I hope she brings me nothing weird...", 15}}},
    {617, 658, {{"I won! Oh, I forgot to tell", 12}, {"you. The loser has to do", 11}, {"whatever the winner says.", 12}}},
    {659, 690, {{"Let's have you taste-test", 16}, {"my special menu!", 12}}},
    {693, 731, {{"You mean I'm your guinea", 16}, {"pig? No! Absolutely not!", 15}}},
    {734, 770, {{"You're not getting away! I'm", 16}, {"famous for never giving up.", 15}}},
    {773, 793, {{"H-hey, wait a second!", 14}}},
    {806, 844, {{"A tie? No way! I'm not letting it", 16}, {"end like that. Let's play again!", 15}}},
    {850, 890, {{"Well... I really need to get", 14}, {"to our meeting place...", 13}}},
    {896, 908, {{"Settled! One more game!", 10}}},
    {11, 70, {{"Oof, I ate too much. Oh,", 14}, {"there's a lookout over there.", 16}, {"Maybe I'll go take a peek.", 15}}},
    {84, 130, {{"Hey, sweetheart. Lost?", 15}, {"I could show you", 12}, {"around if you like.", 13}}},
    {131, 165, {{"All I ask in return is", 15}, {"a little of your time.", 16}}},
    {171, 189, {{"I'll pass, thanks.", 12}}},
    {192, 243, {{"Aw, come on. Nobody knows this", 16}, {"place like I do. I'm practically", 16}, {"the face of this town!", 13}}},
    {249, 254, {{"No, thank you.", 5}}},
    {257, 313, {{"Tch. Fine. We'll settle", 16}, {"it with Oicho-Kabu! If", 16}, {"I win, you do as I say!", 16}}},
    {319, 324, {{"No!", 5}}},
    {330, 375, {{"Why, you... I try to be nice", 14}, {"and this is what I get?", 13}, {"You're asking for it!", 12}}},
    {378, 383, {{"Goodbye!", 5}}},
    {396, 439, {{"Hey, you! Get", 10}, {"back he... Ow!", 10}}},
    {443, 484, {{"Huh? Hey, old man!", 11}, {"You've got some nerve", 12}, {"bumping into me!", 10}}},
    {490, 529, {{"I-I'm sorry. I was in such", 12}, {"a rush, I didn't see you...", 12}}},
    {532, 595, {{"I've got it! Hey, sweetheart!", 15}, {"If you won't keep me company,", 16}, {"this guy can take your place.", 15}}},
    {601, 614, {{"...", 5}}},
    {617, 673, {{"Don't give me that look.", 14}, {"Beat me and I'll let him go.", 15}, {"All right! Oicho-Kabu it is!", 16}}},
    {705, 716, {{"I-I give up!", 9}}},
    {717, 766, {{"Anyone who can beat me must", 15}, {"be something special. From", 14}, {"now on, I'm calling you Boss!", 14}}},
    {772, 789, {{"P-please don't.", 15}}},
    {799, 853, {{"No, ma'am! I've sworn to follow", 16}, {"you for life. If you ever", 16}, {"need anything, I'm your man!", 16}}},
    {859, 877, {{"I-I'd be happy to help too...", 14}}},
    {883, 919, {{"(Like Momotaro gathering followers!)", 16}, {"Thanks, the thought is enough. Bye!", 15}}},
    {951, 1008, {{"Ha ha ha! First place is mine!", 15}, {"Now, sweetheart, you promised", 16}, {"to spend some time with me.", 14}}},
    {1012, 1021, {{"Get lost, old man!", 9}}},
    {1024, 1037, {{"Y-yes, sir...", 7}}},
    {1052, 1076, {{"No, I don't want to", 10}, {"go! Somebody help!", 9}}},
    {1108, 1164, {{"Well, my first time playing", 16}, {"Oicho-Kabu and I won!", 16}, {"Sorry, you two. Goodbye now.", 16}}},
    {1182, 1211, {{"I can't believe I lost!", 13}, {"Where did I go wrong?", 13}}},
    {1214, 1248, {{"I lost to a man who's never", 14}, {"even played before...", 11}}},
    {1280, 1316, {{"What? A tie with you? Guess you", 16}, {"won't be coming with me, then.", 15}}},
    {1322, 1332, {{"Of course I won't!", 8}}},
    {1335, 1351, {{"Then let's play again!", 12}}},
    {1354, 1371, {{"Wh-what about me...?", 11}}},
    {1403, 1455, {{"I did it, miss! I beat that", 16}, {"little punk! I guess", 14}, {"I can do it if I try!", 14}}},
    {1461, 1494, {{"But I tied with a complete", 14}, {"beginner. What a shock...", 14}}},
    {1497, 1543, {{"Give me one more chance,", 12}, {"miss! Stick around, old man!", 13}, {"Let's settle this properly.", 13}}},
    {1549, 1569, {{"Y-you have a point...", 12}}},
    {1575, 1588, {{"...", 5}}},
    {1620, 1662, {{"All three of us got the same", 12}, {"score? What a lousy finish.", 12}, {"Come on, one more game!", 10}}},
    {1668, 1688, {{"Y-yes, you're quite right...", 14}}},
    {1694, 1714, {{"I'm in a hurry, though...", 14}}},
    {1746, 1791, {{"A tie with the old guy? That", 13}, {"doesn't sit right with me.", 12}, {"How about another game?", 12}}},
    {1797, 1817, {{"Y-yes, you're quite right...", 14}}},
    {1820, 1853, {{"I can't believe I", 11}, {"lost to these two...", 13}}},
    {10, 63, {{"What a lovely view! I", 13}, {"wonder if he's already", 14}, {"there. I'd better hurry.", 14}}},
    {67, 128, {{"There's the river. The", 13}, {"meadow should be somewhere", 15}, {"nearby... Hmm. I can't see it.", 14}}},
    {139, 191, {{"Looking for something? I'm a", 15}, {"guide here. I can answer most", 15}, {"questions about the area.", 14}}},
    {197, 249, {{"Oh! Is there a meadow near", 15}, {"that river? There was", 13}, {"one thirteen years ago.", 14}}},
    {255, 307, {{"A meadow? Well, it's", 13}, {"hardly a landmark... I'm", 13}, {"afraid I don't know.", 12}}},
    {308, 343, {{"That temple over there has", 14}, {"been around for ages, though.", 14}}},
    {349, 403, {{"Come to think of it, I remember", 14}, {"hearing a temple bell that", 12}, {"day. It must be near there!", 13}}},
    {409, 459, {{"Look at that sparkle in", 13}, {"your eyes! I'm jealous. I", 12}, {"used to be like that too...", 13}}},
    {463, 503, {{"But at my age, I've lost", 13}, {"the knack. I can only", 11}, {"believe in what I see.", 12}}},
    {509, 519, {{"Oh, surely...", 6}}},
    {525, 590, {{"There's still one thing I", 15}, {"believe in. Can you guess", 15}, {"what it is? Ha... na... fu... da!", 15}}},
    {591, 646, {{"I can't live without hanafuda.", 16}, {"Just talking about it makes", 16}, {"me want to play even more!", 15}}},
    {647, 673, {{"Please play Koi-Koi with", 11}, {"me. You will, won't you?", 10}}},
    {676, 689, {{"...", 5}}},
    {702, 743, {{"I lost. I guess I just don't", 12}, {"have what it takes to", 10}, {"get that sparkle back...", 11}}},
    {749, 782, {{"That's not true! You're", 15}, {"very beautiful.", 13}}},
    {788, 803, {{"Thank you. You're sweet.", 13}}},
    {807, 849, {{"Sorry to have kept", 13}, {"you. We hope you'll", 12}, {"visit us again!", 11}}},
    {862, 897, {{"I won! I still have it in me", 16}, {"to get that sparkle back.", 16}}},
    {898, 946, {{"I feel like good things will", 14}, {"happen if you're around.", 13}, {"Please spend the day with me!", 15}}},
    {949, 976, {{"B-but then I'll never make", 10}, {"it to our meeting place...", 10}}},
    {989, 1023, {{"A draw. But I really want to", 15}, {"settle things between us.", 14}}},
    {1029, 1076, {{"I'm in a hurry,", 10}, {"but... all right.", 11}, {"Let's play again.", 11}}},
    {11, 67, {{"I finally made it to the temple. Is", 16}, {"there a summer festival today? It's", 16}, {"packed! The meadow must be nearby.", 16}}},
    {68, 131, {{"I can't see it. It's getting so", 15}, {"late. What should I do? I'll", 13}, {"ask those people over there.", 14}}},
    {139, 177, {{"Excuse me. There should", 10}, {"be a meadow around here.", 11}, {"Do you know where it is?", 11}}},
    {187, 224, {{"A meadow, huh? Let me think...", 13}, {"Was there one around here?", 13}}},
    {242, 296, {{"Oh, Osamu! Just because she's", 15}, {"a girl, you're making eyes", 14}, {"at her! I'm so done with you!", 15}}},
    {306, 334, {{"N-no, I'm not! How am I", 12}, {"making eyes at her?", 11}}},
    {337, 376, {{"How can you say that with that", 12}, {"goofy grin on your face?", 10}, {"Osamu, you idiot, idiot, idiot!", 11}}},
    {382, 389, {{"Excuse me...", 5}}},
    {392, 428, {{"WHAT? We're in the middle of", 14}, {"something here! Keep quiet!", 13}}},
    {431, 489, {{"Hey, there's no need to talk", 15}, {"to her like that. Sorry,", 13}, {"she's a little spoiled.", 13}}},
    {492, 552, {{"Spoiled? That's it! I've had", 16}, {"enough! You there! We'll", 16}, {"play hanafuda for Osamu!", 16}}},
    {555, 575, {{"Um, I'm really not interested...", 12}}},
    {578, 634, {{"Oh, just shut up! Osamu,", 13}, {"you're playing too. Let's", 14}, {"start a game of Hana-Awase!", 15}}},
    {637, 650, {{"...", 5}}},
    {682, 720, {{"I... I lost. So this", 13}, {"is goodbye, Osamu.", 14}}},
    {723, 729, {{"H-hey...", 4}}},
    {732, 780, {{"I was so happy in the time", 11}, {"we had together. I'll never", 11}, {"forget it, as long as I live...", 12}}},
    {786, 813, {{"Um, I really have", 10}, {"to go now...", 8}}},
    {816, 866, {{"Right! Of course! Hurry up and", 14}, {"take Osamu with you. Don't leave", 15}, {"me here looking so pathetic!", 13}}},
    {867, 916, {{"I don't need your pity!", 14}, {"Just go! And don't ever", 15}, {"let me see you again!", 14}}},
    {919, 942, {{"Look, I keep telling you,", 10}, {"I don't want to break up!", 10}}},
    {945, 976, {{"If you won't leave,", 14}, {"I will! Goodbye!", 12}}},
    {991, 1007, {{"H-hey! Come back! Wait for me!", 12}}},
    {1010, 1048, {{"I have a feeling she just used me", 13}, {"as an excuse to break up with him...", 14}}},
    {1080, 1098, {{"Osamu, we'll be together forever, right? ~", 16}}},
    {1101, 1126, {{"Of course we will,", 9}, {"sweetheart. Always. ~", 11}}},
    {1129, 1155, {{"Excuse me... What exactly", 13}, {"was I doing here?", 10}}},
    {1187, 1233, {{"Osamu came first. Hmm...", 12}, {"Osamu, you have to", 10}, {"choose! Her or me?", 10}}},
    {1236, 1275, {{"You, of course!", 10}, {"You're the only one", 12}, {"I have eyes for.", 10}}},
    {1281, 1297, {{"Oh, Osamu! ~ Mwah!", 12}}},
    {1300, 1326, {{"Excuse me... What exactly", 13}, {"was I doing here?", 10}}},
    {1358, 1390, {{"I won! Osamu, we'll always", 12}, {"be together, won't we? ~", 12}}},
    {1396, 1412, {{"With you, I don't need anything else.", 16}}},
    {1415, 1431, {{"Oh, Osamu! ~ Mwah!", 12}}},
    {1434, 1460, {{"Excuse me... What exactly", 13}, {"was I doing here?", 10}}},
    {1492, 1531, {{"I lost to both of you. Go", 14}, {"on, go wherever you like.", 14}}},
    {1537, 1576, {{"Wait, sweetheart! This isn't what", 16}, {"I wanted. Please let me try again!", 16}}},
    {1582, 1644, {{"Um, I don't feel that way about", 14}, {"him... and we haven't settled", 12}, {"anything yet. Another game?", 13}}},
    {1650, 1671, {{"Y-yeah, sweetheart.", 9}, {"Let's play again.", 7}}},
    {1674, 1706, {{"...All right. I'm", 8}, {"winning this time!", 10}}},
    {1738, 1776, {{"You and I tied for", 11}, {"first? That won't", 10}, {"do. Let's play again.", 11}}},
    {1782, 1813, {{"Two women fighting over me... I'm", 12}, {"not sure how I feel about that.", 12}}},
    {1819, 1847, {{"Um... I really don't feel that way about him...", 16}}},
    {1879, 1915, {{"We all got the same score?", 15}, {"That won't do. Let's play again.", 16}}},
    {1921, 1940, {{"I've had enough...", 11}}},
    {1943, 1974, {{"Two women fighting over me... I'm", 12}, {"not sure how I feel about that.", 12}}},
    {2006, 2033, {{"You and I tied for first. What", 12}, {"do we do now, sweetheart?", 10}}},
    {2036, 2069, {{"That won't do. I can't be with someone", 15}, {"unless he's a better player than I am.", 15}}},
    {2075, 2114, {{"Then let's play again! I'll play as many", 16}, {"times as it takes to prove myself to you!", 16}}},
    {2117, 2136, {{"I've had enough...", 11}}},
    {10, 51, {{"Oh no, look at the time!", 12}, {"If I don't hurry, I", 11}, {"really will be too late.", 12}}},
    {55, 90, {{"I know! The head priest here", 16}, {"must know this area well.", 16}}},
    {91, 140, {{"Oh, could that be him?", 12}, {"Excuse me, are you", 11}, {"the head priest?", 10}}},
    {143, 161, {{"Ho ho ho! How can I help you?", 16}}},
    {167, 204, {{"I think there's a meadow somewhere around", 16}, {"here. Could you tell me where it is?", 16}}},
    {207, 255, {{"I see. You're that eager to", 14}, {"play hanafuda, are you?", 13}, {"Very well. I'll play you.", 13}}},
    {261, 289, {{"No! I didn't come here", 12}, {"to play hanafuda!", 11}}},
    {292, 324, {{"Ah, so Koi-Koi is your game", 14}, {"of choice. Shall we begin?", 13}}},
    {330, 343, {{"...", 5}}},
    {356, 374, {{"Ho ho ho! You've bested me.", 16}}},
    {377, 414, {{"Finally, it's over. Now,", 11}, {"what I wanted to ask was...", 13}}},
    {417, 449, {{"I know, I know. The meadow,", 13}, {"right? I knew all along.", 12}}},
    {453, 502, {{"But I felt you couldn't find", 14}, {"true happiness until you", 13}, {"could beat me. Forgive me.", 14}}},
    {506, 537, {{"Go through the temple grounds.", 14}, {"The meadow's on the other side.", 14}}},
    {543, 561, {{"Thank you, Father.", 16}}},
    {564, 584, {{"My, how you've grown, Karin.", 16}}},
    {590, 604, {{"What? How do you know my name?", 12}}},
    {607, 653, {{"You may not remember me, but", 14}, {"I often used to rock you in", 13}, {"my arms when you were little.", 13}}},
    {656, 694, {{"You did? I don't", 13}, {"remember... I'm sorry.", 14}}},
    {698, 738, {{"But I'm so glad there's still someone", 16}, {"in this town who remembers me.", 15}}},
    {744, 796, {{"It must have been hard. I heard that", 16}, {"losing your parents thirteen years", 15}, {"ago made you shy around strangers.", 15}}},
    {800, 829, {{"Go to the meadow. The boy you", 12}, {"remember will come. I'm sure of it.", 14}}},
    {830, 868, {{"I know he can heal", 12}, {"your heart. Be", 10}, {"happy, Karin.", 10}}},
    {871, 901, {{"Thank you, Father!", 12}, {"I'll do my best!", 11}}},
    {914, 961, {{"Ho ho ho! I win! You've got", 13}, {"a long way to go if you", 13}, {"can't beat me. Ho ho ho!", 13}}},
    {962, 994, {{"Your training starts today! I'm not", 13}, {"letting you go until you can beat me!", 14}}},
    {997, 1038, {{"Wait! There's", 9}, {"somewhere I have to", 12}, {"be! Please, let me go!", 12}}},
    {1041, 1073, {{"You said please? That's the", 13}, {"spirit. Very good, very good.", 14}}},
    {1076, 1093, {{"...Help me...", 9}}},
    {1106, 1157, {{"Ho ho ho! A tie with me? You've still", 16}, {"got a long way to go. I can't tell", 14}, {"you where the meadow is just yet.", 15}}},
    {1163, 1207, {{"Wait, Father! You heard", 12}, {"what I said after all?", 12}, {"Then please tell me!", 11}}},
    {1210, 1225, {{"Ho ho ho! Whatever do you mean?", 13}}},
    {10, 49, {{"At last... I'm finally here. The", 13}, {"place I remember from that day...", 15}}},
    {50, 109, {{"Ryuji isn't here yet. Will he", 13}, {"really come? We made that", 13}, {"promise thirteen years ago.", 14}}},
    {110, 177, {{"It'd be only natural if he'd", 15}, {"forgotten. And yet... I believe", 16}, {"he'll come. I know he will.", 13}}},
    {182, 197, {{"...", 5}}},
    {202, 229, {{"...Karin? Karin Otori?", 11}}},
    {235, 290, {{"Ryuji? It really is", 11}, {"you... We're finally", 11}, {"together again.", 10}}},
    {296, 354, {{"You came. You remembered, even", 15}, {"after thirteen years. I've", 14}, {"wanted to see you for so long.", 15}}},
    {357, 365, {{"Me too.", 6}}},
    {369, 428, {{"A lot happened after that day. There", 16}, {"was so much pain and sadness.", 15}, {"Sometimes I thought I couldn't go on.", 16}}},
    {432, 475, {{"But I think the promise", 12}, {"we made that day is what", 13}, {"kept me going all this time.", 14}}},
    {479, 537, {{"Look, it's the hanafuda card", 16}, {"you gave me. Every time I", 16}, {"looked at it, I thought of you.", 16}}},
    {538, 589, {{"I've waited so long for the day", 14}, {"I could put this card back in", 14}, {"your hand. And now, at last...", 13}}},
    {592, 606, {{"Yes. We're together at last.", 12}}},
    {610, 640, {{"Now that these cards are back", 12}, {"together, maybe you and I...", 11}}},
    {646, 657, {{"Ryuji...", 7}}},
    {663, 688, {{"Oh, look! A shooting star!", 16}}},
};
static_assert(sizeof(pages)/sizeof(*pages)==608);

// ASCII letter patterns, with left bearings removed so narrow letters
// and punctuation take less space than capitals. Slot 126 is a heart.
struct Letter { uint8_t advance; uint8_t rows[7]; };
inline constexpr Letter alphabet[]={
    {3, {0,0,0,0,0,0,0}},
    {2, {16,16,16,16,16,0,16}},
    {4, {20,20,20,0,0,0,0}},
    {6, {10,31,10,10,31,10,0}},
    {6, {4,15,20,14,5,30,4}},
    {6, {25,25,2,4,8,19,19}},
    {6, {12,18,20,8,21,18,13}},
    {3, {8,8,16,0,0,0,0}},
    {4, {4,8,16,16,16,8,4}},
    {4, {16,8,4,4,4,8,16}},
    {6, {0,21,14,31,14,21,0}},
    {6, {0,4,4,31,4,4,0}},
    {3, {0,0,0,0,0,8,16}},
    {6, {0,0,0,31,0,0,0}},
    {2, {0,0,0,0,0,0,16}},
    {6, {1,1,2,4,8,16,16}},
    {6, {14,17,19,21,25,17,14}},
    {4, {8,24,8,8,8,8,28}},
    {6, {14,17,1,2,4,8,31}},
    {6, {30,1,1,14,1,1,30}},
    {6, {2,6,10,18,31,2,2}},
    {6, {31,16,16,30,1,1,30}},
    {6, {6,8,16,30,17,17,14}},
    {6, {31,1,2,4,8,8,8}},
    {6, {14,17,17,14,17,17,14}},
    {6, {14,17,17,15,1,2,12}},
    {2, {0,0,16,0,0,16,0}},
    {3, {0,0,8,0,0,8,16}},
    {5, {2,4,8,16,8,4,2}},
    {6, {0,0,31,0,31,0,0}},
    {5, {16,8,4,2,4,8,16}},
    {6, {14,17,1,2,4,0,4}},
    {6, {14,17,23,21,23,16,14}},
    {6, {14,17,17,31,17,17,17}},
    {6, {30,17,17,30,17,17,30}},
    {6, {15,16,16,16,16,16,15}},
    {6, {30,17,17,17,17,17,30}},
    {6, {31,16,16,30,16,16,31}},
    {6, {31,16,16,30,16,16,16}},
    {6, {15,16,16,23,17,17,15}},
    {6, {17,17,17,31,17,17,17}},
    {4, {28,8,8,8,8,8,28}},
    {6, {7,2,2,2,2,18,12}},
    {6, {17,18,20,24,20,18,17}},
    {6, {16,16,16,16,16,16,31}},
    {6, {17,27,21,21,17,17,17}},
    {6, {17,25,21,21,19,17,17}},
    {6, {14,17,17,17,17,17,14}},
    {6, {30,17,17,30,16,16,16}},
    {6, {14,17,17,17,21,18,13}},
    {6, {30,17,17,30,20,18,17}},
    {6, {15,16,16,14,1,1,30}},
    {6, {31,4,4,4,4,4,4}},
    {6, {17,17,17,17,17,17,14}},
    {6, {17,17,17,17,17,10,4}},
    {6, {17,17,17,21,21,21,10}},
    {6, {17,17,10,4,10,17,17}},
    {6, {17,17,10,4,4,4,4}},
    {6, {31,1,2,4,8,16,31}},
    {4, {28,16,16,16,16,16,28}},
    {6, {16,16,8,4,2,1,1}},
    {4, {28,4,4,4,4,4,28}},
    {6, {4,10,17,0,0,0,0}},
    {6, {0,0,0,0,0,0,31}},
    {4, {16,8,4,0,0,0,0}},
    {6, {0,0,14,1,15,17,15}},
    {6, {16,16,30,17,17,17,30}},
    {6, {0,0,15,16,16,16,15}},
    {6, {1,1,15,17,17,17,15}},
    {6, {0,0,14,17,31,16,15}},
    {6, {6,9,8,28,8,8,8}},
    {6, {0,0,15,17,15,1,14}},
    {6, {16,16,30,17,17,17,17}},
    {4, {8,0,24,8,8,8,28}},
    {5, {2,0,6,2,2,18,12}},
    {5, {16,16,18,20,24,20,18}},
    {4, {24,8,8,8,8,8,28}},
    {6, {0,0,26,21,21,21,21}},
    {6, {0,0,30,17,17,17,17}},
    {6, {0,0,14,17,17,17,14}},
    {6, {0,0,30,17,30,16,16}},
    {6, {0,0,15,17,15,1,1}},
    {6, {0,0,22,25,16,16,16}},
    {6, {0,0,15,16,14,1,30}},
    {6, {8,8,28,8,8,9,6}},
    {6, {0,0,17,17,17,19,13}},
    {6, {0,0,17,17,17,10,4}},
    {6, {0,0,17,17,21,21,10}},
    {6, {0,0,17,10,4,10,17}},
    {6, {0,0,17,17,15,1,14}},
    {6, {0,0,31,2,4,8,31}},
    {4, {4,8,8,16,8,8,4}},
    {2, {16,16,16,16,16,16,16}},
    {4, {16,8,8,4,8,8,16}},
    {6, {0,10,31,31,14,4,0}},
};

inline constexpr uint32_t font=0x32d020, script=0x33e000;
inline constexpr unsigned tileBytes=112;

// Each page has at most 48 tiles. Five rotating slots keep the surrounding
// pages resident while the game advances through the dialogue. Avoid the
// low character codes, which also have punctuation and lip-sync behavior.
inline unsigned code(unsigned chapter,unsigned page,unsigned row,unsigned slot) {
    if(page==chapters[chapter].first && !row && !slot) return 500+chapter;
    return 256+(page%5)*48+16*row+slot;
}

// Read palette signatures directly from the verified cartridge.
inline uint32_t cartWord(const uint8_t* rom,unsigned address) {
    const uint8_t* p=rom+address;
    return uint32_t(p[0])<<24 | uint32_t(p[1])<<16 | uint32_t(p[2])<<8 | p[3];
}
inline uint16_t read16(const uint32_t* ram,uint32_t address) {
    return uint16_t(ram[address/4]>>((address&2)?0:16));
}
inline void put16(uint32_t* ram,uint32_t address,uint16_t value) {
    unsigned shift=(address&2)?0:16;
    auto& dest=ram[address/4];
    dest=(dest&~(0xffffu<<shift))|(uint32_t(value)<<shift);
}
inline uint16_t token(const uint8_t* rom,const Chapter& ch,unsigned pos) {
    auto p=rom+ch.rom+2*pos;
    return uint16_t(p[0]|(uint32_t(p[1])<<8));
}

inline void install(uint32_t* ram,const uint8_t* rom,unsigned chapter) {
    auto& ch=chapters[chapter];
    for(unsigned i=ch.first;i<ch.end;++i) {
        const auto& page=pages[i];
        unsigned row=0,slot=0;
        for(unsigned pos=page.first;pos<page.end;++pos) {
            auto original=token(rom,ch,pos);
            if(original>=0xff00 && original!=0xfffd) {
                // Parameters are raw numbers, not printable character IDs.
                pos+=original==0xffe0 || original==0xffe2?3:original==0xffe1?2:1;
                continue;
            }
            unsigned replacement;
            if(slot==page.rows[row].cells) {
                replacement=0xfffd;
                ++row;
                slot=0;
            } else replacement=code(chapter,i,row,slot++);
            put16(ram,script+2*pos,uint16_t(replacement));
        }
    }
}

// The original renderer advances 14 texels per 16x14 glyph. Generate
// matching overlap at the edges, with the game's white ink, black outline
// and transparent palette indices. Use the game's live three rows of 16
// tile IDs as the reveal cursor. The script clock and scene commands can
// stop anywhere. Commit each English word only once all of its tiles fit.
// Rebuild earlier tiles as well if a word straddles a tile boundary.
inline unsigned visibleCells(const uint32_t* ram,unsigned chapter,unsigned page,unsigned y) {
    unsigned limit=pages[page].rows[y].cells, n=0;
    while(n<limit && read16(ram,0xd8060+2*(y*16+n))==code(chapter,page,y,n)) ++n;
    return n;
}
inline const char* completeWords(const Row& row,unsigned visible) {
    const char* end=row.line;
    unsigned width=0;
    for(const char* p=row.line;*p;++p) {
        width+=alphabet[unsigned(*p)-32].advance;
        if(width>14*visible) break;
        if(!p[1] || p[1]==' ') end=p+1;
    }
    return end;
}
inline void renderRow(uint32_t* ram,unsigned chapter,unsigned page,unsigned y) {
    const auto& row=pages[page].rows[y];
    if(!row.cells) return;
    constexpr int pitch=16*14+4;
    uint8_t ink[14][pitch]={};
    int x=1;
    auto visible=visibleCells(ram,chapter,page,y);
    auto end=completeWords(row,visible);
    for(const char* p=row.line;p<end;++p) {
        const auto& g=alphabet[unsigned(*p)-32];
        for(int j=0;j<9;++j) {
            unsigned bits=g.rows[(j*7+3)/9];
            for(int k=0;k<5;++k)
                if((bits&(16>>k)) && x+k<pitch-1) ink[2+j][x+k]=1;
        }
        x+=g.advance;
    }
    auto pixel=[&](int a,int b) {
        if(b<=0 || b>=13 || a<=0 || a>=pitch-1) return 5;
        if(ink[b][a]) return 0;
        for(int j=-1;j<=1;++j) for(int k=-1;k<=1;++k)
            if(ink[b+j][a+k]) return 4;
        return 5;
    };
    auto* bytes=reinterpret_cast<uint8_t*>(ram);
    for(unsigned cell=0;cell<row.cells;++cell) {
        unsigned address=font+tileBytes*code(chapter,page,y,cell);
        for(int j=0;j<14;++j) for(int k=0;k<16;k+=2) {
            int a=int(cell)*14+k+1;
            auto value=uint8_t((pixel(a,j)<<4)|pixel(a+1,j));
            bytes[(address++)^3]=value;
        }
    }
}
inline void stage(uint32_t *ram,unsigned chapter,unsigned cursor) {
    const auto& ch=chapters[chapter];
    unsigned page=ch.first;
    while(page+1<ch.end && cursor>pages[page].end+1u) ++page;
    unsigned from=page>ch.first?page-1:page;
    for(unsigned i=from;i<ch.end && i<=page+1;++i)
        for(unsigned line=0;line<3;++line) renderRow(ram,chapter,i,line);
}
// These are the same CI4 name sprites used by character selection and
// conversations. Copy the cartridge's blank nameplate, then typeset the
// name using the game's existing white and dark palette entries.
inline void names(uint32_t* ram,const uint8_t* rom) {
    constexpr unsigned first=0x0a7700, start=0x082b00, length=512;
    static constexpr const char* actors[]={
        "Ryuji","Karin","Tsubame","Fujiko","Kirimaru","Koichi",
        "Natsumi","Yayoi","Miharu","Go","Kenta","Shizuku","Shuzo","Aya","Dogen"
    };
    if(ram[0xa9700/4]!=hana_script::cartWord(rom,0x84b00) || ram[0xa9704/4]!=hana_script::cartWord(rom,0x84b04)) return;
    auto* bytes=reinterpret_cast<uint8_t*>(ram);
    auto equal=[&](unsigned p) {
        return bytes[(first+p)^3]==rom[start+p];
    };
    if(!equal(2*32+4) || !equal(5*32+5) || !equal(6*32+18)) return;
    for(unsigned i=0;i<15*length;i+=37)
        if(!equal(i)) return;
    for(unsigned i=0;i<15;++i) {
        unsigned address=first+i*length;
        for(unsigned p=0;p<length;++p)
            bytes[(address+p)^3]=rom[start+15*length+p];
        auto pixel=[&](unsigned x,unsigned y,unsigned color) {
            auto& b=bytes[(address+y*32+x/2)^3];
            b=uint8_t((x&1)?(b&240)|color:(b&15)|(color<<4));
        };
        unsigned width=0;
        for(auto p=actors[i];*p;++p) width+=alphabet[*p-32].advance;
        for(int pass=0;pass<2;++pass) {
            unsigned x=(65-width)/2;
            for(auto p=actors[i];*p;++p) {
                const auto& g=alphabet[*p-32];
                for(unsigned j=0;j<9;++j)
                    for(unsigned k=0;k<5;++k)
                        if(g.rows[(j*7+3)/9]&(16>>k)) {
                            if(pass) pixel(x+k,3+j,9);
                            else for(unsigned b=0;b<3;++b)
                                for(unsigned a=0;a<3;++a)
                                    pixel(x+k+a-1,j+2+b,7);
                        }
                x+=g.advance;
            }
        }
    }
}

} // namespace hana_script

// Hook called before retro_run. The host has already verified the revision.
// All writes are to the loaded game data, never to the supplied cartridge.
inline void hanaScript(uint32_t* ram,size_t ramSize,const uint8_t* rom,size_t romSize,bool draw=true) {
    using namespace hana_script;
    if(!ram || ramSize<0x340000 || !rom || romSize!=0x800000) return;
    names(ram,rom);
    if(ram[0xd8220/4]!=(0x80000000u | script) || ram[0x32d000/4]!=hana_script::cartWord(rom,0x1d3270) ||
       ram[0x32d004/4]!=hana_script::cartWord(rom,0x1d3274)) return;
    unsigned cursor=ram[0xd8100/4];
    if(!cursor || cursor>=0x1000) return;
    for(unsigned k=0;k<sizeof(chapters)/sizeof(*chapters);++k) {
        auto& ch=chapters[k];
        auto first=read16(ram,script+2*ch.firstLetter);
        bool installed=first==500+k;
        if(!installed && first!=token(rom,ch,ch.firstLetter)) continue;
        bool same=true;
        unsigned limit=installed?ch.firstLetter:20;
        for(unsigned pos=0;pos<limit;++pos)
            if(read16(ram,script+2*pos)!=token(rom,ch,pos)) {
                same=false;
                break;
            }
        if(!same) continue;
        if(!installed) install(ram,rom,k);
        if (draw) stage(ram,k,cursor);
        return;
    }
}
