// Reverb model tuning values
//
// Written by Jezar at Dreampoint, June 2000
// http://www.dreampoint.co.uk
// This code is public domain

#ifndef _tuning_
#define _tuning_

constexpr int	numcombs		= 8;
constexpr int	numallpasses	= 4;
constexpr float	muted			= 0;
constexpr float	fixedgain		= 0.015f;
constexpr float scalewet		= 3;
constexpr float scaledry		= 2;
constexpr float scaledamp		= 0.4f;
constexpr float scaleroom		= 0.28f;
constexpr float offsetroom		= 0.7f;
constexpr float initialroom		= 0.5f;
constexpr float initialdamp		= 0.5f;
constexpr float initialwet		= 1/scalewet;
constexpr float initialdry		= 0;
constexpr float initialwidth	= 1;
constexpr float initialmode		= 0;
constexpr float freezemode		= 0.5f;
constexpr int	stereospread	= 23;

// These values assume 44.1KHz sample rate
// they will probably be OK for 48KHz sample rate
// but would need scaling for 96KHz (or other) sample rates.
// The values were obtained by listening tests.				
constexpr int combtuningL1		= 1116;
constexpr int combtuningR1		= 1116+stereospread;
constexpr int combtuningL2		= 1188;
constexpr int combtuningR2		= 1188+stereospread;
constexpr int combtuningL3		= 1277;
constexpr int combtuningR3		= 1277+stereospread;
constexpr int combtuningL4		= 1356;
constexpr int combtuningR4		= 1356+stereospread;
constexpr int combtuningL5		= 1422;
constexpr int combtuningR5		= 1422+stereospread;
constexpr int combtuningL6		= 1491;
constexpr int combtuningR6		= 1491+stereospread;
constexpr int combtuningL7		= 1557;
constexpr int combtuningR7		= 1557+stereospread;
constexpr int combtuningL8		= 1617;
constexpr int combtuningR8		= 1617+stereospread;
constexpr int allpasstuningL1	= 556;
constexpr int allpasstuningR1	= 556+stereospread;
constexpr int allpasstuningL2	= 441;
constexpr int allpasstuningR2	= 441+stereospread;
constexpr int allpasstuningL3	= 341;
constexpr int allpasstuningR3	= 341+stereospread;
constexpr int allpasstuningL4	= 225;
constexpr int allpasstuningR4	= 225+stereospread;

// Different character
/*
constexpr int combtuningL1 = 1557;
constexpr int combtuningR1 = 1557 + stereospread;
constexpr int combtuningL2 = 1617;
constexpr int combtuningR2 = 1617 + stereospread;
constexpr int combtuningL3 = 1491;					
constexpr int combtuningR3 = 1491 + stereospread;
constexpr int combtuningL4 = 1422;					
constexpr int combtuningR4 = 1422 + stereospread;
constexpr int combtuningL5 = 1277;					
constexpr int combtuningR5 = 1277 + stereospread;
constexpr int combtuningL6 = 1356;					
constexpr int combtuningR6 = 1356 + stereospread;
constexpr int combtuningL7 = 1188;					
constexpr int combtuningR7 = 1188 + stereospread;
constexpr int combtuningL8 = 1116;					
constexpr int combtuningR8 = 1116 + stereospread;
constexpr int allpasstuningL1 = 225;				
constexpr int allpasstuningR1 = 225 + stereospread;
constexpr int allpasstuningL2 = 556;				
constexpr int allpasstuningR2 = 556 + stereospread;
constexpr int allpasstuningL3 = 441;				
constexpr int allpasstuningR3 = 441 + stereospread;
constexpr int allpasstuningL4 = 341;				
constexpr int allpasstuningR4 = 341 + stereospread;
*/

#endif//_tuning_

//ends