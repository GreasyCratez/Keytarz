// Written by tools/panel.py: do not edit. The order and the ids are permanent.
#pragma once
#include "mpc_plugin.h"
namespace kz {
enum Param { kvolume, kd1oct, kd1wave, kd1f0, kd1f1, kd1f2, kd1f3, kd1level, kmode, kd2oct, kd2wave, kd2f0, kd2f1, kd2f2, kd2f3, kd2level, kd2int, kd2det, knoise, kcutoff, kreso, ktrack, kpolar, kegint, ktrig, kchorus, ke1att, ke1dec, ke1bp, ke1slp, ke1sus, ke1rel, ke2att, ke2dec, ke2bp, ke2slp, ke2sus, ke2rel, ke3att, ke3dec, ke3bp, ke3slp, ke3sus, ke3rel, kmgfreq, kmgdly, kmgdco, kmgvcf, kbend, ktune, kdmix, kdtime, kdfb, kdtone, kmodcut, kmodres, kfm, ksmooth, kdrift, kvelf, kvell, kspread, kdrive, khiss, kprog, kkeymode, khold, kstart, kstep, kwrite, kclear, kdown, kup, knum1, knum2, knum3, knum4, knum5, knum6, knum7, knum8, kprogpara, kspeed, ksync, ksel, klcd, ks0, ks1, ks2, ks3, ks4, ks5, ks6, ks7, ks8, ks9, ks10, ks11, ks12, ks13, ks14, ks15, ks16, ks17, ks18, ks19, ks20, ks21, ks22, ks23, ks24, ks25, ks26, ks27, ks28, ks29, ks30, ks31, kwpic1, kwpic2, kseqinfo, kg1_0, kg1_1, kg1_2, kg1_3, kg1_4, kg1_5, kg1_6, kg1_7, kg1_8, kg1_9, kg1_10, kg1_11, kg1_12, kg1_13, kg1_14, kg1_15, kg1_16, kg1_17, kg1_18, kg1_19, kg1_20, kg1_21, kg1_22, kg1_23, kg1_24, kg1_25, kg1_26, kg1_27, kg1_28, kg1_29, kg1_30, kg1_31, kg1_32, kg1_33, kg1_34, kg1_35, kg1_36, kg1_37, kg1_38, kg1_39, kg1_40, kg1_41, kg1_42, kg1_43, kg1_44, kg1_45, kg1_46, kg1_47, kg2_0, kg2_1, kg2_2, kg2_3, kg2_4, kg2_5, kg2_6, kg2_7, kg2_8, kg2_9, kg2_10, kg2_11, kg2_12, kg2_13, kg2_14, kg2_15, kg2_16, kg2_17, kg2_18, kg2_19, kg2_20, kg2_21, kg2_22, kg2_23, kg2_24, kg2_25, kg2_26, kg2_27, kg2_28, kg2_29, kg2_30, kg2_31, kg2_32, kg2_33, kg2_34, kg2_35, kg2_36, kg2_37, kg2_38, kg2_39, kg2_40, kg2_41, kg2_42, kg2_43, kg2_44, kg2_45, kg2_46, kg2_47, kg3_0, kg3_1, kg3_2, kg3_3, kg3_4, kg3_5, kg3_6, kg3_7, kg3_8, kg3_9, kg3_10, kg3_11, kg3_12, kg3_13, kg3_14, kg3_15, kg3_16, kg3_17, kg3_18, kg3_19, kg3_20, kg3_21, kg3_22, kg3_23, kg3_24, kg3_25, kg3_26, kg3_27, kg3_28, kg3_29, kg3_30, kg3_31, kg3_32, kg3_33, kg3_34, kg3_35, kg3_36, kg3_37, kg3_38, kg3_39, kg3_40, kg3_41, kg3_42, kg3_43, kg3_44, kg3_45, kg3_46, kg3_47, kflt0, kflt1, kflt2, kflt3, kflt4, kflt5, kflt6, kflt7, kflt8, kflt9, kflt10, kflt11, kflt12, kflt13, kflt14, kflt15, kflt16, kflt17, kflt18, kflt19, kflt20, kflt21, kflt22, kflt23, kflt24, kflt25, kflt26, kflt27, kflt28, kflt29, kflt30, kflt31, kflt32, kflt33, kflt34, kflt35, kflt36, kflt37, kflt38, kflt39, kflt40, kflt41, kflt42, kflt43, kflt44, kflt45, kflt46, kflt47, Count };
constexpr int kSound = 64, kDisplay = 86, kTableN = 47, kCols = 48;
static const int kTable[kTableN] = {kd1oct, kd1wave, kd1f0, kd1f1, kd1f2, kd1f3, kd1level, kmode, kd2oct, kd2wave, kd2f0, kd2f1, kd2f2, kd2f3, kd2level, kd2int, kd2det, knoise, kcutoff, kreso, ktrack, kpolar, kegint, ktrig, kchorus, ke1att, ke1dec, ke1bp, ke1slp, ke1sus, ke1rel, ke2att, ke2dec, ke2bp, ke2slp, ke2sus, ke2rel, ke3att, ke3dec, ke3bp, ke3slp, ke3sus, ke3rel, kmgfreq, kmgdly, kmgdco, kmgvcf};
static const int kNumber[kTableN] = {11, 12, 13, 14, 15, 16, 17, 18, 21, 22, 23, 24, 25, 26, 27, 31, 32, 33, 41, 42, 43, 44, 45, 46, 48, 51, 52, 53, 54, 55, 56, 61, 62, 63, 64, 65, 66, 71, 72, 73, 74, 75, 76, 81, 82, 83, 84};
inline mpc::Param descriptor(int i) {
    switch (i) {
    case 0: { mpc::Param p = mpc::intParam("volume","Volume",0,100,70); p.automatable = true; return p; }
    case 1: { mpc::Param p = mpc::choiceParam("d1oct","DCO1 Octave",{"Low","Mid","High"},1); p.automatable = true; return p; }
    case 2: { mpc::Param p = mpc::choiceParam("d1wave","DCO1 Wave",{"Sqr","Saw"},1); p.automatable = true; return p; }
    case 3: { mpc::Param p = mpc::choiceParam("d1f0","DCO1 16'",{"Off","On"},1); p.automatable = true; return p; }
    case 4: { mpc::Param p = mpc::choiceParam("d1f1","DCO1 8'",{"Off","On"},1); p.automatable = true; return p; }
    case 5: { mpc::Param p = mpc::choiceParam("d1f2","DCO1 4'",{"Off","On"},0); p.automatable = true; return p; }
    case 6: { mpc::Param p = mpc::choiceParam("d1f3","DCO1 2'",{"Off","On"},0); p.automatable = true; return p; }
    case 7: { mpc::Param p = mpc::intParam("d1level","DCO1 Level",0,31,31); p.automatable = true; return p; }
    case 8: { mpc::Param p = mpc::choiceParam("mode","DCO Mode",{"Whl","Dbl"},0); p.automatable = true; return p; }
    case 9: { mpc::Param p = mpc::choiceParam("d2oct","DCO2 Octave",{"Low","Mid","High"},1); p.automatable = true; return p; }
    case 10: { mpc::Param p = mpc::choiceParam("d2wave","DCO2 Wave",{"Sqr","Saw"},1); p.automatable = true; return p; }
    case 11: { mpc::Param p = mpc::choiceParam("d2f0","DCO2 16'",{"Off","On"},0); p.automatable = true; return p; }
    case 12: { mpc::Param p = mpc::choiceParam("d2f1","DCO2 8'",{"Off","On"},1); p.automatable = true; return p; }
    case 13: { mpc::Param p = mpc::choiceParam("d2f2","DCO2 4'",{"Off","On"},0); p.automatable = true; return p; }
    case 14: { mpc::Param p = mpc::choiceParam("d2f3","DCO2 2'",{"Off","On"},0); p.automatable = true; return p; }
    case 15: { mpc::Param p = mpc::intParam("d2level","DCO2 Level",0,31,26); p.automatable = true; return p; }
    case 16: { mpc::Param p = mpc::intParam("d2int","DCO2 Interval",0,12,0); p.automatable = true; return p; }
    case 17: { mpc::Param p = mpc::intParam("d2det","DCO2 Detune",0,3,1); p.automatable = true; return p; }
    case 18: { mpc::Param p = mpc::intParam("noise","Noise Level",0,15,0); p.automatable = true; return p; }
    case 19: { mpc::Param p = mpc::intParam("cutoff","VCF Cutoff",0,99,60); p.automatable = true; return p; }
    case 20: { mpc::Param p = mpc::intParam("reso","VCF Resonance",0,15,3); p.automatable = true; return p; }
    case 21: { mpc::Param p = mpc::choiceParam("track","VCF Kbd Track",{"Off","Half","Full"},1); p.automatable = true; return p; }
    case 22: { mpc::Param p = mpc::choiceParam("polar","VCF Polarity",{"Nor","Inv"},0); p.automatable = true; return p; }
    case 23: { mpc::Param p = mpc::intParam("egint","VCF EG Int",0,15,7); p.automatable = true; return p; }
    case 24: { mpc::Param p = mpc::choiceParam("trig","VCF Trigger",{"Sgl","Mlt"},0); p.automatable = true; return p; }
    case 25: { mpc::Param p = mpc::choiceParam("chorus","Chorus",{"Off","On"},1); p.automatable = true; return p; }
    case 26: { mpc::Param p = mpc::intParam("e1att","DEG1 Attack",0,31,0); p.automatable = true; return p; }
    case 27: { mpc::Param p = mpc::intParam("e1dec","DEG1 Decay",0,31,18); p.automatable = true; return p; }
    case 28: { mpc::Param p = mpc::intParam("e1bp","DEG1 Break Pt",0,31,26); p.automatable = true; return p; }
    case 29: { mpc::Param p = mpc::intParam("e1slp","DEG1 Slope",0,31,16); p.automatable = true; return p; }
    case 30: { mpc::Param p = mpc::intParam("e1sus","DEG1 Sustain",0,31,24); p.automatable = true; return p; }
    case 31: { mpc::Param p = mpc::intParam("e1rel","DEG1 Release",0,31,10); p.automatable = true; return p; }
    case 32: { mpc::Param p = mpc::intParam("e2att","DEG2 Attack",0,31,0); p.automatable = true; return p; }
    case 33: { mpc::Param p = mpc::intParam("e2dec","DEG2 Decay",0,31,20); p.automatable = true; return p; }
    case 34: { mpc::Param p = mpc::intParam("e2bp","DEG2 Break Pt",0,31,22); p.automatable = true; return p; }
    case 35: { mpc::Param p = mpc::intParam("e2slp","DEG2 Slope",0,31,18); p.automatable = true; return p; }
    case 36: { mpc::Param p = mpc::intParam("e2sus","DEG2 Sustain",0,31,20); p.automatable = true; return p; }
    case 37: { mpc::Param p = mpc::intParam("e2rel","DEG2 Release",0,31,10); p.automatable = true; return p; }
    case 38: { mpc::Param p = mpc::intParam("e3att","DEG3 Attack",0,31,0); p.automatable = true; return p; }
    case 39: { mpc::Param p = mpc::intParam("e3dec","DEG3 Decay",0,31,17); p.automatable = true; return p; }
    case 40: { mpc::Param p = mpc::intParam("e3bp","DEG3 Break Pt",0,31,14); p.automatable = true; return p; }
    case 41: { mpc::Param p = mpc::intParam("e3slp","DEG3 Slope",0,31,16); p.automatable = true; return p; }
    case 42: { mpc::Param p = mpc::intParam("e3sus","DEG3 Sustain",0,31,8); p.automatable = true; return p; }
    case 43: { mpc::Param p = mpc::intParam("e3rel","DEG3 Release",0,31,12); p.automatable = true; return p; }
    case 44: { mpc::Param p = mpc::intParam("mgfreq","MG Frequency",0,15,8); p.automatable = true; return p; }
    case 45: { mpc::Param p = mpc::intParam("mgdly","MG Delay",0,15,0); p.automatable = true; return p; }
    case 46: { mpc::Param p = mpc::intParam("mgdco","MG DCO",0,15,0); p.automatable = true; return p; }
    case 47: { mpc::Param p = mpc::intParam("mgvcf","MG VCF",0,15,0); p.automatable = true; return p; }
    case 48: { mpc::Param p = mpc::intParam("bend","Bend",0,12,2); p.automatable = true; return p; }
    case 49: { mpc::Param p = mpc::intParam("tune","Tune",-50,50,0); p.automatable = true; return p; }
    case 50: { mpc::Param p = mpc::intParam("dmix","Delay Mix",0,100,0); p.automatable = true; return p; }
    case 51: { mpc::Param p = mpc::intParam("dtime","Delay Time",20,800,320); p.automatable = true; return p; }
    case 52: { mpc::Param p = mpc::intParam("dfb","Delay Feedbk",0,90,35); p.automatable = true; return p; }
    case 53: { mpc::Param p = mpc::intParam("dtone","Delay Tone",0,100,55); p.automatable = true; return p; }
    case 54: { mpc::Param p = mpc::intParam("modcut","Mod Cutoff",-99,99,0); p.automatable = true; return p; }
    case 55: { mpc::Param p = mpc::intParam("modres","Mod Reso",0,15,0); p.automatable = true; return p; }
    case 56: { mpc::Param p = mpc::intParam("fm","DCO>VCF FM",0,100,0); p.automatable = true; return p; }
    case 57: { mpc::Param p = mpc::choiceParam("smooth","Smooth",{"Off","On"},0); p.automatable = true; return p; }
    case 58: { mpc::Param p = mpc::intParam("drift","Drift",0,100,0); p.automatable = true; return p; }
    case 59: { mpc::Param p = mpc::intParam("velf","Vel>Filter",0,100,0); p.automatable = true; return p; }
    case 60: { mpc::Param p = mpc::intParam("vell","Vel>Level",0,100,0); p.automatable = true; return p; }
    case 61: { mpc::Param p = mpc::intParam("spread","Spread",0,100,0); p.automatable = true; return p; }
    case 62: { mpc::Param p = mpc::intParam("drive","Drive",0,100,0); p.automatable = true; return p; }
    case 63: { mpc::Param p = mpc::intParam("hiss","Chorus Hiss",0,100,0); p.automatable = true; return p; }
    case 64: { mpc::Param p = mpc::intParam("prog","Program No",0,63,0); p.automatable = false; return p; }
    case 65: { mpc::Param p = mpc::choiceParam("keymode","Key Mode",{"Poly","Chord"},0); p.automatable = false; return p; }
    case 66: { mpc::Param p = mpc::choiceParam("hold","Hold",{"Off","On"},0); p.automatable = false; return p; }
    case 67: { mpc::Param p = mpc::choiceParam("start","Seq Start",{"Off","On"},0); p.automatable = false; return p; }
    case 68: { mpc::Param p = mpc::choiceParam("step","Seq Step",{"Off","On"},0); p.automatable = false; return p; }
    case 69: { mpc::Param p = mpc::choiceParam("write","Seq Write",{"Off","On"},0); p.automatable = false; return p; }
    case 70: { mpc::Param p = mpc::choiceParam("clear","Seq Clear",{"Off","On"},0); p.automatable = false; return p; }
    case 71: { mpc::Param p = mpc::choiceParam("down","Value Down",{"Off","On"},0); p.automatable = false; return p; }
    case 72: { mpc::Param p = mpc::choiceParam("up","Value Up",{"Off","On"},0); p.automatable = false; return p; }
    case 73: { mpc::Param p = mpc::choiceParam("num1","Number 1",{"Off","On"},0); p.automatable = false; return p; }
    case 74: { mpc::Param p = mpc::choiceParam("num2","Number 2",{"Off","On"},0); p.automatable = false; return p; }
    case 75: { mpc::Param p = mpc::choiceParam("num3","Number 3",{"Off","On"},0); p.automatable = false; return p; }
    case 76: { mpc::Param p = mpc::choiceParam("num4","Number 4",{"Off","On"},0); p.automatable = false; return p; }
    case 77: { mpc::Param p = mpc::choiceParam("num5","Number 5",{"Off","On"},0); p.automatable = false; return p; }
    case 78: { mpc::Param p = mpc::choiceParam("num6","Number 6",{"Off","On"},0); p.automatable = false; return p; }
    case 79: { mpc::Param p = mpc::choiceParam("num7","Number 7",{"Off","On"},0); p.automatable = false; return p; }
    case 80: { mpc::Param p = mpc::choiceParam("num8","Number 8",{"Off","On"},0); p.automatable = false; return p; }
    case 81: { mpc::Param p = mpc::choiceParam("progpara","Prog Para",{"Off","On"},0); p.automatable = false; return p; }
    case 82: { mpc::Param p = mpc::intParam("speed","Seq Speed",0,100,40); p.automatable = true; return p; }
    case 83: { mpc::Param p = mpc::choiceParam("sync","Seq Clock",{"Speed","MPC"},0); p.automatable = true; return p; }
    case 84: { mpc::Param p = mpc::choiceParam("sel","Parameter No",{"11","12","13","14","15","16","17","18","21","22","23","24","25","26","27","31","32","33","41","42","43","44","45","46","48","51","52","53","54","55","56","61","62","63","64","65","66","71","72","73","74","75","76","81","82","83","84"},18); p.automatable = false; return p; }
    case 85: { mpc::Param p = mpc::intParam("lcd","Value",0,6015,0); p.automatable = false; return p; }
    case 86: { mpc::Param p = mpc::intParam("s0","Seq Cell 1",0,1023,0); p.automatable = false; return p; }
    case 87: { mpc::Param p = mpc::intParam("s1","Seq Cell 2",0,1023,0); p.automatable = false; return p; }
    case 88: { mpc::Param p = mpc::intParam("s2","Seq Cell 3",0,1023,0); p.automatable = false; return p; }
    case 89: { mpc::Param p = mpc::intParam("s3","Seq Cell 4",0,1023,0); p.automatable = false; return p; }
    case 90: { mpc::Param p = mpc::intParam("s4","Seq Cell 5",0,1023,0); p.automatable = false; return p; }
    case 91: { mpc::Param p = mpc::intParam("s5","Seq Cell 6",0,1023,0); p.automatable = false; return p; }
    case 92: { mpc::Param p = mpc::intParam("s6","Seq Cell 7",0,1023,0); p.automatable = false; return p; }
    case 93: { mpc::Param p = mpc::intParam("s7","Seq Cell 8",0,1023,0); p.automatable = false; return p; }
    case 94: { mpc::Param p = mpc::intParam("s8","Seq Cell 9",0,1023,0); p.automatable = false; return p; }
    case 95: { mpc::Param p = mpc::intParam("s9","Seq Cell 10",0,1023,0); p.automatable = false; return p; }
    case 96: { mpc::Param p = mpc::intParam("s10","Seq Cell 11",0,1023,0); p.automatable = false; return p; }
    case 97: { mpc::Param p = mpc::intParam("s11","Seq Cell 12",0,1023,0); p.automatable = false; return p; }
    case 98: { mpc::Param p = mpc::intParam("s12","Seq Cell 13",0,1023,0); p.automatable = false; return p; }
    case 99: { mpc::Param p = mpc::intParam("s13","Seq Cell 14",0,1023,0); p.automatable = false; return p; }
    case 100: { mpc::Param p = mpc::intParam("s14","Seq Cell 15",0,1023,0); p.automatable = false; return p; }
    case 101: { mpc::Param p = mpc::intParam("s15","Seq Cell 16",0,1023,0); p.automatable = false; return p; }
    case 102: { mpc::Param p = mpc::intParam("s16","Seq Cell 17",0,1023,0); p.automatable = false; return p; }
    case 103: { mpc::Param p = mpc::intParam("s17","Seq Cell 18",0,1023,0); p.automatable = false; return p; }
    case 104: { mpc::Param p = mpc::intParam("s18","Seq Cell 19",0,1023,0); p.automatable = false; return p; }
    case 105: { mpc::Param p = mpc::intParam("s19","Seq Cell 20",0,1023,0); p.automatable = false; return p; }
    case 106: { mpc::Param p = mpc::intParam("s20","Seq Cell 21",0,1023,0); p.automatable = false; return p; }
    case 107: { mpc::Param p = mpc::intParam("s21","Seq Cell 22",0,1023,0); p.automatable = false; return p; }
    case 108: { mpc::Param p = mpc::intParam("s22","Seq Cell 23",0,1023,0); p.automatable = false; return p; }
    case 109: { mpc::Param p = mpc::intParam("s23","Seq Cell 24",0,1023,0); p.automatable = false; return p; }
    case 110: { mpc::Param p = mpc::intParam("s24","Seq Cell 25",0,1023,0); p.automatable = false; return p; }
    case 111: { mpc::Param p = mpc::intParam("s25","Seq Cell 26",0,1023,0); p.automatable = false; return p; }
    case 112: { mpc::Param p = mpc::intParam("s26","Seq Cell 27",0,1023,0); p.automatable = false; return p; }
    case 113: { mpc::Param p = mpc::intParam("s27","Seq Cell 28",0,1023,0); p.automatable = false; return p; }
    case 114: { mpc::Param p = mpc::intParam("s28","Seq Cell 29",0,1023,0); p.automatable = false; return p; }
    case 115: { mpc::Param p = mpc::intParam("s29","Seq Cell 30",0,1023,0); p.automatable = false; return p; }
    case 116: { mpc::Param p = mpc::intParam("s30","Seq Cell 31",0,1023,0); p.automatable = false; return p; }
    case 117: { mpc::Param p = mpc::intParam("s31","Seq Cell 32",0,1023,0); p.automatable = false; return p; }
    case 118: { mpc::Param p = mpc::intParam("wpic1","Wave Pic 1",0,31,3); p.automatable = false; return p; }
    case 119: { mpc::Param p = mpc::intParam("wpic2","Wave Pic 2",0,31,2); p.automatable = false; return p; }
    case 120: { mpc::Param p = mpc::intParam("seqinfo","Seq Info",0,65535,0); p.automatable = false; return p; }
    case 121: { mpc::Param p = mpc::intParam("g1_0","Curve1 0",0,32,0); p.automatable = false; return p; }
    case 122: { mpc::Param p = mpc::intParam("g1_1","Curve1 1",0,32,0); p.automatable = false; return p; }
    case 123: { mpc::Param p = mpc::intParam("g1_2","Curve1 2",0,32,0); p.automatable = false; return p; }
    case 124: { mpc::Param p = mpc::intParam("g1_3","Curve1 3",0,32,0); p.automatable = false; return p; }
    case 125: { mpc::Param p = mpc::intParam("g1_4","Curve1 4",0,32,0); p.automatable = false; return p; }
    case 126: { mpc::Param p = mpc::intParam("g1_5","Curve1 5",0,32,0); p.automatable = false; return p; }
    case 127: { mpc::Param p = mpc::intParam("g1_6","Curve1 6",0,32,0); p.automatable = false; return p; }
    case 128: { mpc::Param p = mpc::intParam("g1_7","Curve1 7",0,32,0); p.automatable = false; return p; }
    case 129: { mpc::Param p = mpc::intParam("g1_8","Curve1 8",0,32,0); p.automatable = false; return p; }
    case 130: { mpc::Param p = mpc::intParam("g1_9","Curve1 9",0,32,0); p.automatable = false; return p; }
    case 131: { mpc::Param p = mpc::intParam("g1_10","Curve1 10",0,32,0); p.automatable = false; return p; }
    case 132: { mpc::Param p = mpc::intParam("g1_11","Curve1 11",0,32,0); p.automatable = false; return p; }
    case 133: { mpc::Param p = mpc::intParam("g1_12","Curve1 12",0,32,0); p.automatable = false; return p; }
    case 134: { mpc::Param p = mpc::intParam("g1_13","Curve1 13",0,32,0); p.automatable = false; return p; }
    case 135: { mpc::Param p = mpc::intParam("g1_14","Curve1 14",0,32,0); p.automatable = false; return p; }
    case 136: { mpc::Param p = mpc::intParam("g1_15","Curve1 15",0,32,0); p.automatable = false; return p; }
    case 137: { mpc::Param p = mpc::intParam("g1_16","Curve1 16",0,32,0); p.automatable = false; return p; }
    case 138: { mpc::Param p = mpc::intParam("g1_17","Curve1 17",0,32,0); p.automatable = false; return p; }
    case 139: { mpc::Param p = mpc::intParam("g1_18","Curve1 18",0,32,0); p.automatable = false; return p; }
    case 140: { mpc::Param p = mpc::intParam("g1_19","Curve1 19",0,32,0); p.automatable = false; return p; }
    case 141: { mpc::Param p = mpc::intParam("g1_20","Curve1 20",0,32,0); p.automatable = false; return p; }
    case 142: { mpc::Param p = mpc::intParam("g1_21","Curve1 21",0,32,0); p.automatable = false; return p; }
    case 143: { mpc::Param p = mpc::intParam("g1_22","Curve1 22",0,32,0); p.automatable = false; return p; }
    case 144: { mpc::Param p = mpc::intParam("g1_23","Curve1 23",0,32,0); p.automatable = false; return p; }
    case 145: { mpc::Param p = mpc::intParam("g1_24","Curve1 24",0,32,0); p.automatable = false; return p; }
    case 146: { mpc::Param p = mpc::intParam("g1_25","Curve1 25",0,32,0); p.automatable = false; return p; }
    case 147: { mpc::Param p = mpc::intParam("g1_26","Curve1 26",0,32,0); p.automatable = false; return p; }
    case 148: { mpc::Param p = mpc::intParam("g1_27","Curve1 27",0,32,0); p.automatable = false; return p; }
    case 149: { mpc::Param p = mpc::intParam("g1_28","Curve1 28",0,32,0); p.automatable = false; return p; }
    case 150: { mpc::Param p = mpc::intParam("g1_29","Curve1 29",0,32,0); p.automatable = false; return p; }
    case 151: { mpc::Param p = mpc::intParam("g1_30","Curve1 30",0,32,0); p.automatable = false; return p; }
    case 152: { mpc::Param p = mpc::intParam("g1_31","Curve1 31",0,32,0); p.automatable = false; return p; }
    case 153: { mpc::Param p = mpc::intParam("g1_32","Curve1 32",0,32,0); p.automatable = false; return p; }
    case 154: { mpc::Param p = mpc::intParam("g1_33","Curve1 33",0,32,0); p.automatable = false; return p; }
    case 155: { mpc::Param p = mpc::intParam("g1_34","Curve1 34",0,32,0); p.automatable = false; return p; }
    case 156: { mpc::Param p = mpc::intParam("g1_35","Curve1 35",0,32,0); p.automatable = false; return p; }
    case 157: { mpc::Param p = mpc::intParam("g1_36","Curve1 36",0,32,0); p.automatable = false; return p; }
    case 158: { mpc::Param p = mpc::intParam("g1_37","Curve1 37",0,32,0); p.automatable = false; return p; }
    case 159: { mpc::Param p = mpc::intParam("g1_38","Curve1 38",0,32,0); p.automatable = false; return p; }
    case 160: { mpc::Param p = mpc::intParam("g1_39","Curve1 39",0,32,0); p.automatable = false; return p; }
    case 161: { mpc::Param p = mpc::intParam("g1_40","Curve1 40",0,32,0); p.automatable = false; return p; }
    case 162: { mpc::Param p = mpc::intParam("g1_41","Curve1 41",0,32,0); p.automatable = false; return p; }
    case 163: { mpc::Param p = mpc::intParam("g1_42","Curve1 42",0,32,0); p.automatable = false; return p; }
    case 164: { mpc::Param p = mpc::intParam("g1_43","Curve1 43",0,32,0); p.automatable = false; return p; }
    case 165: { mpc::Param p = mpc::intParam("g1_44","Curve1 44",0,32,0); p.automatable = false; return p; }
    case 166: { mpc::Param p = mpc::intParam("g1_45","Curve1 45",0,32,0); p.automatable = false; return p; }
    case 167: { mpc::Param p = mpc::intParam("g1_46","Curve1 46",0,32,0); p.automatable = false; return p; }
    case 168: { mpc::Param p = mpc::intParam("g1_47","Curve1 47",0,32,0); p.automatable = false; return p; }
    case 169: { mpc::Param p = mpc::intParam("g2_0","Curve2 0",0,32,0); p.automatable = false; return p; }
    case 170: { mpc::Param p = mpc::intParam("g2_1","Curve2 1",0,32,0); p.automatable = false; return p; }
    case 171: { mpc::Param p = mpc::intParam("g2_2","Curve2 2",0,32,0); p.automatable = false; return p; }
    case 172: { mpc::Param p = mpc::intParam("g2_3","Curve2 3",0,32,0); p.automatable = false; return p; }
    case 173: { mpc::Param p = mpc::intParam("g2_4","Curve2 4",0,32,0); p.automatable = false; return p; }
    case 174: { mpc::Param p = mpc::intParam("g2_5","Curve2 5",0,32,0); p.automatable = false; return p; }
    case 175: { mpc::Param p = mpc::intParam("g2_6","Curve2 6",0,32,0); p.automatable = false; return p; }
    case 176: { mpc::Param p = mpc::intParam("g2_7","Curve2 7",0,32,0); p.automatable = false; return p; }
    case 177: { mpc::Param p = mpc::intParam("g2_8","Curve2 8",0,32,0); p.automatable = false; return p; }
    case 178: { mpc::Param p = mpc::intParam("g2_9","Curve2 9",0,32,0); p.automatable = false; return p; }
    case 179: { mpc::Param p = mpc::intParam("g2_10","Curve2 10",0,32,0); p.automatable = false; return p; }
    case 180: { mpc::Param p = mpc::intParam("g2_11","Curve2 11",0,32,0); p.automatable = false; return p; }
    case 181: { mpc::Param p = mpc::intParam("g2_12","Curve2 12",0,32,0); p.automatable = false; return p; }
    case 182: { mpc::Param p = mpc::intParam("g2_13","Curve2 13",0,32,0); p.automatable = false; return p; }
    case 183: { mpc::Param p = mpc::intParam("g2_14","Curve2 14",0,32,0); p.automatable = false; return p; }
    case 184: { mpc::Param p = mpc::intParam("g2_15","Curve2 15",0,32,0); p.automatable = false; return p; }
    case 185: { mpc::Param p = mpc::intParam("g2_16","Curve2 16",0,32,0); p.automatable = false; return p; }
    case 186: { mpc::Param p = mpc::intParam("g2_17","Curve2 17",0,32,0); p.automatable = false; return p; }
    case 187: { mpc::Param p = mpc::intParam("g2_18","Curve2 18",0,32,0); p.automatable = false; return p; }
    case 188: { mpc::Param p = mpc::intParam("g2_19","Curve2 19",0,32,0); p.automatable = false; return p; }
    case 189: { mpc::Param p = mpc::intParam("g2_20","Curve2 20",0,32,0); p.automatable = false; return p; }
    case 190: { mpc::Param p = mpc::intParam("g2_21","Curve2 21",0,32,0); p.automatable = false; return p; }
    case 191: { mpc::Param p = mpc::intParam("g2_22","Curve2 22",0,32,0); p.automatable = false; return p; }
    case 192: { mpc::Param p = mpc::intParam("g2_23","Curve2 23",0,32,0); p.automatable = false; return p; }
    case 193: { mpc::Param p = mpc::intParam("g2_24","Curve2 24",0,32,0); p.automatable = false; return p; }
    case 194: { mpc::Param p = mpc::intParam("g2_25","Curve2 25",0,32,0); p.automatable = false; return p; }
    case 195: { mpc::Param p = mpc::intParam("g2_26","Curve2 26",0,32,0); p.automatable = false; return p; }
    case 196: { mpc::Param p = mpc::intParam("g2_27","Curve2 27",0,32,0); p.automatable = false; return p; }
    case 197: { mpc::Param p = mpc::intParam("g2_28","Curve2 28",0,32,0); p.automatable = false; return p; }
    case 198: { mpc::Param p = mpc::intParam("g2_29","Curve2 29",0,32,0); p.automatable = false; return p; }
    case 199: { mpc::Param p = mpc::intParam("g2_30","Curve2 30",0,32,0); p.automatable = false; return p; }
    case 200: { mpc::Param p = mpc::intParam("g2_31","Curve2 31",0,32,0); p.automatable = false; return p; }
    case 201: { mpc::Param p = mpc::intParam("g2_32","Curve2 32",0,32,0); p.automatable = false; return p; }
    case 202: { mpc::Param p = mpc::intParam("g2_33","Curve2 33",0,32,0); p.automatable = false; return p; }
    case 203: { mpc::Param p = mpc::intParam("g2_34","Curve2 34",0,32,0); p.automatable = false; return p; }
    case 204: { mpc::Param p = mpc::intParam("g2_35","Curve2 35",0,32,0); p.automatable = false; return p; }
    case 205: { mpc::Param p = mpc::intParam("g2_36","Curve2 36",0,32,0); p.automatable = false; return p; }
    case 206: { mpc::Param p = mpc::intParam("g2_37","Curve2 37",0,32,0); p.automatable = false; return p; }
    case 207: { mpc::Param p = mpc::intParam("g2_38","Curve2 38",0,32,0); p.automatable = false; return p; }
    case 208: { mpc::Param p = mpc::intParam("g2_39","Curve2 39",0,32,0); p.automatable = false; return p; }
    case 209: { mpc::Param p = mpc::intParam("g2_40","Curve2 40",0,32,0); p.automatable = false; return p; }
    case 210: { mpc::Param p = mpc::intParam("g2_41","Curve2 41",0,32,0); p.automatable = false; return p; }
    case 211: { mpc::Param p = mpc::intParam("g2_42","Curve2 42",0,32,0); p.automatable = false; return p; }
    case 212: { mpc::Param p = mpc::intParam("g2_43","Curve2 43",0,32,0); p.automatable = false; return p; }
    case 213: { mpc::Param p = mpc::intParam("g2_44","Curve2 44",0,32,0); p.automatable = false; return p; }
    case 214: { mpc::Param p = mpc::intParam("g2_45","Curve2 45",0,32,0); p.automatable = false; return p; }
    case 215: { mpc::Param p = mpc::intParam("g2_46","Curve2 46",0,32,0); p.automatable = false; return p; }
    case 216: { mpc::Param p = mpc::intParam("g2_47","Curve2 47",0,32,0); p.automatable = false; return p; }
    case 217: { mpc::Param p = mpc::intParam("g3_0","Curve3 0",0,32,0); p.automatable = false; return p; }
    case 218: { mpc::Param p = mpc::intParam("g3_1","Curve3 1",0,32,0); p.automatable = false; return p; }
    case 219: { mpc::Param p = mpc::intParam("g3_2","Curve3 2",0,32,0); p.automatable = false; return p; }
    case 220: { mpc::Param p = mpc::intParam("g3_3","Curve3 3",0,32,0); p.automatable = false; return p; }
    case 221: { mpc::Param p = mpc::intParam("g3_4","Curve3 4",0,32,0); p.automatable = false; return p; }
    case 222: { mpc::Param p = mpc::intParam("g3_5","Curve3 5",0,32,0); p.automatable = false; return p; }
    case 223: { mpc::Param p = mpc::intParam("g3_6","Curve3 6",0,32,0); p.automatable = false; return p; }
    case 224: { mpc::Param p = mpc::intParam("g3_7","Curve3 7",0,32,0); p.automatable = false; return p; }
    case 225: { mpc::Param p = mpc::intParam("g3_8","Curve3 8",0,32,0); p.automatable = false; return p; }
    case 226: { mpc::Param p = mpc::intParam("g3_9","Curve3 9",0,32,0); p.automatable = false; return p; }
    case 227: { mpc::Param p = mpc::intParam("g3_10","Curve3 10",0,32,0); p.automatable = false; return p; }
    case 228: { mpc::Param p = mpc::intParam("g3_11","Curve3 11",0,32,0); p.automatable = false; return p; }
    case 229: { mpc::Param p = mpc::intParam("g3_12","Curve3 12",0,32,0); p.automatable = false; return p; }
    case 230: { mpc::Param p = mpc::intParam("g3_13","Curve3 13",0,32,0); p.automatable = false; return p; }
    case 231: { mpc::Param p = mpc::intParam("g3_14","Curve3 14",0,32,0); p.automatable = false; return p; }
    case 232: { mpc::Param p = mpc::intParam("g3_15","Curve3 15",0,32,0); p.automatable = false; return p; }
    case 233: { mpc::Param p = mpc::intParam("g3_16","Curve3 16",0,32,0); p.automatable = false; return p; }
    case 234: { mpc::Param p = mpc::intParam("g3_17","Curve3 17",0,32,0); p.automatable = false; return p; }
    case 235: { mpc::Param p = mpc::intParam("g3_18","Curve3 18",0,32,0); p.automatable = false; return p; }
    case 236: { mpc::Param p = mpc::intParam("g3_19","Curve3 19",0,32,0); p.automatable = false; return p; }
    case 237: { mpc::Param p = mpc::intParam("g3_20","Curve3 20",0,32,0); p.automatable = false; return p; }
    case 238: { mpc::Param p = mpc::intParam("g3_21","Curve3 21",0,32,0); p.automatable = false; return p; }
    case 239: { mpc::Param p = mpc::intParam("g3_22","Curve3 22",0,32,0); p.automatable = false; return p; }
    case 240: { mpc::Param p = mpc::intParam("g3_23","Curve3 23",0,32,0); p.automatable = false; return p; }
    case 241: { mpc::Param p = mpc::intParam("g3_24","Curve3 24",0,32,0); p.automatable = false; return p; }
    case 242: { mpc::Param p = mpc::intParam("g3_25","Curve3 25",0,32,0); p.automatable = false; return p; }
    case 243: { mpc::Param p = mpc::intParam("g3_26","Curve3 26",0,32,0); p.automatable = false; return p; }
    case 244: { mpc::Param p = mpc::intParam("g3_27","Curve3 27",0,32,0); p.automatable = false; return p; }
    case 245: { mpc::Param p = mpc::intParam("g3_28","Curve3 28",0,32,0); p.automatable = false; return p; }
    case 246: { mpc::Param p = mpc::intParam("g3_29","Curve3 29",0,32,0); p.automatable = false; return p; }
    case 247: { mpc::Param p = mpc::intParam("g3_30","Curve3 30",0,32,0); p.automatable = false; return p; }
    case 248: { mpc::Param p = mpc::intParam("g3_31","Curve3 31",0,32,0); p.automatable = false; return p; }
    case 249: { mpc::Param p = mpc::intParam("g3_32","Curve3 32",0,32,0); p.automatable = false; return p; }
    case 250: { mpc::Param p = mpc::intParam("g3_33","Curve3 33",0,32,0); p.automatable = false; return p; }
    case 251: { mpc::Param p = mpc::intParam("g3_34","Curve3 34",0,32,0); p.automatable = false; return p; }
    case 252: { mpc::Param p = mpc::intParam("g3_35","Curve3 35",0,32,0); p.automatable = false; return p; }
    case 253: { mpc::Param p = mpc::intParam("g3_36","Curve3 36",0,32,0); p.automatable = false; return p; }
    case 254: { mpc::Param p = mpc::intParam("g3_37","Curve3 37",0,32,0); p.automatable = false; return p; }
    case 255: { mpc::Param p = mpc::intParam("g3_38","Curve3 38",0,32,0); p.automatable = false; return p; }
    case 256: { mpc::Param p = mpc::intParam("g3_39","Curve3 39",0,32,0); p.automatable = false; return p; }
    case 257: { mpc::Param p = mpc::intParam("g3_40","Curve3 40",0,32,0); p.automatable = false; return p; }
    case 258: { mpc::Param p = mpc::intParam("g3_41","Curve3 41",0,32,0); p.automatable = false; return p; }
    case 259: { mpc::Param p = mpc::intParam("g3_42","Curve3 42",0,32,0); p.automatable = false; return p; }
    case 260: { mpc::Param p = mpc::intParam("g3_43","Curve3 43",0,32,0); p.automatable = false; return p; }
    case 261: { mpc::Param p = mpc::intParam("g3_44","Curve3 44",0,32,0); p.automatable = false; return p; }
    case 262: { mpc::Param p = mpc::intParam("g3_45","Curve3 45",0,32,0); p.automatable = false; return p; }
    case 263: { mpc::Param p = mpc::intParam("g3_46","Curve3 46",0,32,0); p.automatable = false; return p; }
    case 264: { mpc::Param p = mpc::intParam("g3_47","Curve3 47",0,32,0); p.automatable = false; return p; }
    case 265: { mpc::Param p = mpc::intParam("flt0","Filt 0",0,32,0); p.automatable = false; return p; }
    case 266: { mpc::Param p = mpc::intParam("flt1","Filt 1",0,32,0); p.automatable = false; return p; }
    case 267: { mpc::Param p = mpc::intParam("flt2","Filt 2",0,32,0); p.automatable = false; return p; }
    case 268: { mpc::Param p = mpc::intParam("flt3","Filt 3",0,32,0); p.automatable = false; return p; }
    case 269: { mpc::Param p = mpc::intParam("flt4","Filt 4",0,32,0); p.automatable = false; return p; }
    case 270: { mpc::Param p = mpc::intParam("flt5","Filt 5",0,32,0); p.automatable = false; return p; }
    case 271: { mpc::Param p = mpc::intParam("flt6","Filt 6",0,32,0); p.automatable = false; return p; }
    case 272: { mpc::Param p = mpc::intParam("flt7","Filt 7",0,32,0); p.automatable = false; return p; }
    case 273: { mpc::Param p = mpc::intParam("flt8","Filt 8",0,32,0); p.automatable = false; return p; }
    case 274: { mpc::Param p = mpc::intParam("flt9","Filt 9",0,32,0); p.automatable = false; return p; }
    case 275: { mpc::Param p = mpc::intParam("flt10","Filt 10",0,32,0); p.automatable = false; return p; }
    case 276: { mpc::Param p = mpc::intParam("flt11","Filt 11",0,32,0); p.automatable = false; return p; }
    case 277: { mpc::Param p = mpc::intParam("flt12","Filt 12",0,32,0); p.automatable = false; return p; }
    case 278: { mpc::Param p = mpc::intParam("flt13","Filt 13",0,32,0); p.automatable = false; return p; }
    case 279: { mpc::Param p = mpc::intParam("flt14","Filt 14",0,32,0); p.automatable = false; return p; }
    case 280: { mpc::Param p = mpc::intParam("flt15","Filt 15",0,32,0); p.automatable = false; return p; }
    case 281: { mpc::Param p = mpc::intParam("flt16","Filt 16",0,32,0); p.automatable = false; return p; }
    case 282: { mpc::Param p = mpc::intParam("flt17","Filt 17",0,32,0); p.automatable = false; return p; }
    case 283: { mpc::Param p = mpc::intParam("flt18","Filt 18",0,32,0); p.automatable = false; return p; }
    case 284: { mpc::Param p = mpc::intParam("flt19","Filt 19",0,32,0); p.automatable = false; return p; }
    case 285: { mpc::Param p = mpc::intParam("flt20","Filt 20",0,32,0); p.automatable = false; return p; }
    case 286: { mpc::Param p = mpc::intParam("flt21","Filt 21",0,32,0); p.automatable = false; return p; }
    case 287: { mpc::Param p = mpc::intParam("flt22","Filt 22",0,32,0); p.automatable = false; return p; }
    case 288: { mpc::Param p = mpc::intParam("flt23","Filt 23",0,32,0); p.automatable = false; return p; }
    case 289: { mpc::Param p = mpc::intParam("flt24","Filt 24",0,32,0); p.automatable = false; return p; }
    case 290: { mpc::Param p = mpc::intParam("flt25","Filt 25",0,32,0); p.automatable = false; return p; }
    case 291: { mpc::Param p = mpc::intParam("flt26","Filt 26",0,32,0); p.automatable = false; return p; }
    case 292: { mpc::Param p = mpc::intParam("flt27","Filt 27",0,32,0); p.automatable = false; return p; }
    case 293: { mpc::Param p = mpc::intParam("flt28","Filt 28",0,32,0); p.automatable = false; return p; }
    case 294: { mpc::Param p = mpc::intParam("flt29","Filt 29",0,32,0); p.automatable = false; return p; }
    case 295: { mpc::Param p = mpc::intParam("flt30","Filt 30",0,32,0); p.automatable = false; return p; }
    case 296: { mpc::Param p = mpc::intParam("flt31","Filt 31",0,32,0); p.automatable = false; return p; }
    case 297: { mpc::Param p = mpc::intParam("flt32","Filt 32",0,32,0); p.automatable = false; return p; }
    case 298: { mpc::Param p = mpc::intParam("flt33","Filt 33",0,32,0); p.automatable = false; return p; }
    case 299: { mpc::Param p = mpc::intParam("flt34","Filt 34",0,32,0); p.automatable = false; return p; }
    case 300: { mpc::Param p = mpc::intParam("flt35","Filt 35",0,32,0); p.automatable = false; return p; }
    case 301: { mpc::Param p = mpc::intParam("flt36","Filt 36",0,32,0); p.automatable = false; return p; }
    case 302: { mpc::Param p = mpc::intParam("flt37","Filt 37",0,32,0); p.automatable = false; return p; }
    case 303: { mpc::Param p = mpc::intParam("flt38","Filt 38",0,32,0); p.automatable = false; return p; }
    case 304: { mpc::Param p = mpc::intParam("flt39","Filt 39",0,32,0); p.automatable = false; return p; }
    case 305: { mpc::Param p = mpc::intParam("flt40","Filt 40",0,32,0); p.automatable = false; return p; }
    case 306: { mpc::Param p = mpc::intParam("flt41","Filt 41",0,32,0); p.automatable = false; return p; }
    case 307: { mpc::Param p = mpc::intParam("flt42","Filt 42",0,32,0); p.automatable = false; return p; }
    case 308: { mpc::Param p = mpc::intParam("flt43","Filt 43",0,32,0); p.automatable = false; return p; }
    case 309: { mpc::Param p = mpc::intParam("flt44","Filt 44",0,32,0); p.automatable = false; return p; }
    case 310: { mpc::Param p = mpc::intParam("flt45","Filt 45",0,32,0); p.automatable = false; return p; }
    case 311: { mpc::Param p = mpc::intParam("flt46","Filt 46",0,32,0); p.automatable = false; return p; }
    case 312: { mpc::Param p = mpc::intParam("flt47","Filt 47",0,32,0); p.automatable = false; return p; }
    default: return {};
    }
}
}
