// Adapted from PracticeDrummer_v1.0.amxd. Only the fixed bundled score generator runs here.
var cfgMode=0,cfgStyle=0,cfgPattern=0,cfgMeter=0,cfgRhythm=0,cfgManualBpm=120.0;
var cfgFill=2,cfgFillType=0,cfgIntensity=55,cfgSwing=50,cfgHumanize=4;
var notes={kick:36,snare:38,chh:42,ohh:46,lowtom:41,midtom:45,hightom:48,crash:49,ride:51};
var partNo={kick:0,snare:1,chh:2,ohh:3,lowtom:4,midtom:5,hightom:6,crash:7,ride:8};
var meterTable=[[4,4],[3,4],[6,8],[5,4],[5,8],[7,8],[9,8],[12,8],[2,4],[7,4]];
var step=0;
function clamp(v,a,b){return Math.max(a,Math.min(b,v));}
function bpmNow(){return clamp(cfgManualBpm,30,300);}
function subdivPerQuarter(){
    if(cfgRhythm===0)return 4;   // groove grid = 16ths
    if(cfgRhythm===1)return 1;   // bar only (clock still quarter)
    if(cfgRhythm===2)return 1;   // quarter
    if(cfgRhythm===3||cfgRhythm===4)return 2;
    if(cfgRhythm===5||cfgRhythm===13)return 3;
    if(cfgRhythm===6||cfgRhythm===7)return 4;
    if(cfgRhythm===8)return 5;
    if(cfgRhythm===9)return 6;
    if(cfgRhythm===10)return 7;
    if(cfgRhythm===11)return 8;
    if(cfgRhythm===12)return 9;
    return 4;
}
function baseStepMs(){return 60000.0/bpmNow()/subdivPerQuarter();}
function swingEligible(){return cfgRhythm===0||cfgRhythm===3||cfgRhythm===4||cfgRhythm===6||cfgRhythm===7;}
function intervalFor(s){
    var base=baseStepMs(),v=base;
    if(swingEligible()){
        var amt=(cfgSwing-50)/25.0;
        var shift=base*0.333*amt;
        v=((s%2)===0)?(base+shift):(base-shift);
    }
    // Tuplet practice must stay mathematically even. Humanize still affects velocity,
    // but does not move triplet / 5..9-tuplet timing and accidentally create a shuffle.
    var strictTuplet=(cfgRhythm===5||(cfgRhythm>=8&&cfgRhythm<=12));
    if(cfgHumanize>0&&!strictTuplet)v+=(randomUnit()*2-1)*cfgHumanize*0.35;
    return clamp(v,12,4000);
}
function stepsPerBar(){
    var m=meterTable[cfgMeter]||[4,4];
    return Math.max(1,Math.round(m[0]*(4.0/m[1])*subdivPerQuarter()));
}
function fillEvery(){return cfgFill===0?0:(cfgFill===1?2:(cfgFill===2?4:(cfgFill===3?8:16)));}
function has(a,x){for(var i=0;i<a.length;i++)if(a[i]===x)return true;return false;}
function uniqPush(a,x){if(!has(a,x))a.push(x);}

function normalGroove(s,spb,bar){
    var n=Math.floor((s*16)/spb);if(n>15)n=15;
    var k=[],sn=[],hh=[],oh=[],rd=[],ghost=[];
    // 0 ROCK
    if(cfgStyle===0){k=[0,6,8,11];sn=[4,12];hh=[0,2,4,6,8,10,12,14];}
    // 1 POP
    else if(cfgStyle===1){k=[0,7,8,10];sn=[4,12];hh=[0,2,4,6,8,10,12,14];}
    // 2 HIP HOP
    else if(cfgStyle===2){k=[0,3,8,10,14];sn=[4,12];hh=[0,2,4,6,8,10,12,14];ghost=[7,15];}
    // 3 8 BEAT
    else if(cfgStyle===3){k=[0,8,10];sn=[4,12];hh=[0,2,4,6,8,10,12,14];}
    // 4 16 BEAT
    else if(cfgStyle===4){k=[0,6,8,11];sn=[4,12];hh=[0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15];}
    // 5 SHUFFLE (groove approximation; exact shuffle also available in RHYTHM)
    else if(cfgStyle===5){k=[0,8,11];sn=[4,12];hh=[0,3,4,7,8,11,12,15];}
    // 6 FUNK
    else if(cfgStyle===6){k=[0,3,7,10,14];sn=[4,12];hh=[0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15];ghost=[2,7,10,15];}
    // 7 JAZZ
    else if(cfgStyle===7){k=[0,10];sn=[4,12];rd=[0,3,6,8,11,14];hh=[4,12];ghost=[15];}
    // 8 BLUES
    else if(cfgStyle===8){k=[0,8,11];sn=[4,12];rd=[0,3,6,8,11,14];}
    // 9 TECHNO
    else if(cfgStyle===9){k=[0,4,8,12];sn=[4,12];hh=[0,2,4,6,8,10,12,14];oh=[6,14];}
    // 10 HOUSE
    else if(cfgStyle===10){k=[0,4,8,12];sn=[4,12];hh=[2,6,10,14];oh=[6,14];}
    // 11 COUNTRY
    else if(cfgStyle===11){k=[0,8,10];sn=[4,12];hh=[0,2,4,6,8,10,12,14];rd=[0,4,8,12];}
    // 12 REGGAE / one-drop
    else if(cfgStyle===12){k=[8];sn=[8];hh=[0,2,4,6,8,10,12,14];oh=[14];}
    // 13 CLAVE 3-2 (two-bar son clave)
    else if(cfgStyle===13){sn=(bar%2===0)?[0,6,12]:[4,8];hh=[0,4,8,12];}
    // 14 CLAVE 2-3
    else if(cfgStyle===14){sn=(bar%2===0)?[4,8]:[0,6,12];hh=[0,4,8,12];}
    // 15 SALSA
    else if(cfgStyle===15){k=[0,10];sn=(bar%2===0)?[0,6,12]:[4,8];hh=[0,2,4,6,8,10,12,14];}
    // 16 RUMBA
    else if(cfgStyle===16){k=[0,10];sn=(bar%2===0)?[0,6,10]:[4,8];hh=[0,2,4,6,8,10,12,14];}
    // 17 BOSSA NOVA
    else if(cfgStyle===17){k=[0,7,8,15];sn=[3,6,11,14];hh=[0,2,4,6,8,10,12,14];}
    // 18 SAMBA
    else if(cfgStyle===18){k=[0,3,8,11,14];sn=[4,12];hh=[0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15];}
    // 19 WALTZ (works best with 3/4)
    else if(cfgStyle===19){k=[0];sn=[5,10];rd=[0,5,10];}
    // 20 TANGO
    else if(cfgStyle===20){k=[0,6,8,12];sn=[4,10,14];hh=[0,4,8,12];}
    // 21 MAMBO
    else if(cfgStyle===21){k=[0,8];sn=[3,6,10,12,15];hh=[0,2,4,6,8,10,12,14];}
    // 22 CHA-CHA
    else if(cfgStyle===22){k=[0,8];sn=[4,10,12,14];hh=[0,2,4,6,8,10,12,14];}
    // 23 MARCH
    else if(cfgStyle===23){k=[0,8];sn=[4,6,12,14];hh=[0,4,8,12];}
    // 24 DISCO
    else if(cfgStyle===24){k=[0,4,8,12];sn=[4,12];hh=[0,2,4,6,8,10,12,14];oh=[2,6,10,14];}
    // 25 SOUL / R&B
    else if(cfgStyle===25){k=[0,7,8,11];sn=[4,12];hh=[0,2,4,6,8,10,12,14];ghost=[3,10,15];}
    // 26 METAL
    else if(cfgStyle===26){k=[0,2,4,6,8,10,12,14];sn=[4,12];hh=[0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15];rd=[0,2,4,6,8,10,12,14];}
    // 27 PUNK
    else if(cfgStyle===27){k=[0,3,8,11,14];sn=[4,12];hh=[0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15];}
    // 28 TRAP
    else if(cfgStyle===28){k=[0,7,10,14];sn=[8];hh=[0,2,4,6,8,10,12,14];ghost=[11,15];}
    // 29 BREAKBEAT
    else if(cfgStyle===29){k=[0,3,8,10,14];sn=[4,11,12];hh=[0,2,4,6,8,10,12,14];ghost=[7,15];}
    // 30 DRUM & BASS
    else if(cfgStyle===30){k=[0,6,10];sn=[4,12];hh=[0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15];oh=[7,15];}
    // 31 GARAGE
    else if(cfgStyle===31){k=[0,7,10,14];sn=[4,12];hh=[0,2,4,6,8,10,12,14];oh=[6,14];}
    // 32 AFROBEAT
    else if(cfgStyle===32){k=[0,3,7,10,14];sn=[4,9,12];hh=[0,2,4,6,8,10,12,14];ghost=[6,15];}
    // 33 NEW ORLEANS
    else if(cfgStyle===33){k=[0,6,8,14];sn=[3,4,10,12,15];rd=[0,3,6,8,11,14];ghost=[7,13];}
    // 34 LATIN ROCK
    else if(cfgStyle===34){k=[0,3,8,11,14];sn=[4,12];hh=[0,2,4,6,8,10,12,14];ghost=[6,10];}
    // 35 BALLAD
    else {k=[0,8];sn=[4,12];hh=[0,4,8,12];oh=[14];}

    // Pattern presets are real playback variations, not labels only.
    if(cfgPattern===1){ // ALT
        uniqPush(k,(cfgStyle===9||cfgStyle===10)?14:2); uniqPush(k,11);
        if(cfgStyle===7||cfgStyle===8)ghost=ghost.concat([7,15]);
        if(cfgStyle===12)uniqPush(oh,6);
    }else if(cfgPattern===2){ // DRIVE
        uniqPush(k,14);uniqPush(k,15); for(var q=0;q<16;q++)uniqPush(hh,q);
        // DRIVE should sound like a complete drum-machine pattern, not only kick/toms.
        if(cfgStyle===0||cfgStyle===1||cfgStyle===11){rd=[0,2,4,6,8,10,12,14];hh=[];}
        else if(cfgStyle===9||cfgStyle===10){uniqPush(oh,2);uniqPush(oh,6);uniqPush(oh,10);uniqPush(oh,14);}
        else if(cfgStyle!==7&&cfgStyle!==8){uniqPush(oh,7);uniqPush(oh,15);}
    }else if(cfgPattern===3){ // HALF-TIME
        sn=[8]; k=[0,6,12]; hh=[0,2,4,6,8,10,12,14]; ghost=[7,15];
        if(cfgStyle===9||cfgStyle===10)k=[0,4,8,12];
    }else if(cfgPattern===4){ // SYNCOPATED
        [3,7,11,15].forEach(function(x){uniqPush(k,x);}); ghost=ghost.concat([2,6,10,14]);
    }else if(cfgPattern===5){ // BUSY
        [2,3,7,10,14,15].forEach(function(x){uniqPush(k,x);}); ghost=ghost.concat([1,3,7,9,11,15]);
        for(var z=0;z<16;z++)uniqPush(hh,z);
    }else if(cfgPattern===6){ // SPARSE
        k=k.filter(function(x){return x===0||x===8;}); sn=sn.filter(function(x){return x===4||x===8||x===12;});
        hh=hh.filter(function(x){return x%4===0;}); oh=[]; ghost=[];
    }else if(cfgPattern===7){ // BREAKS
        k=[0,8]; sn=[4,12,15]; hh=[0,2,4,6,8,10,12]; ghost=[11,14];
        rd=[]; if((bar%2)===1){uniqPush(k,14);uniqPush(oh,14);}
    }else if(cfgPattern===8){ // 4-ON-FLOOR
        k=[0,4,8,12]; sn=[4,12]; hh=[0,2,4,6,8,10,12,14];
        if(cfgStyle===9||cfgStyle===10)oh=[2,6,10,14];
    }else if(cfgPattern===9){ // BACKBEAT
        k=[0,8,10]; sn=[4,12]; hh=[0,2,4,6,8,10,12,14]; ghost=[];
    }else if(cfgPattern===10){ // DOUBLE-TIME
        k=[0,3,8,11,14]; sn=[2,6,10,14]; hh=[0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15];
        ghost=[5,13];
    }else if(cfgPattern===11){ // GHOST NOTES
        ghost=ghost.concat([2,3,6,7,10,11,14,15]);
        for(var gh=0;gh<16;gh+=2)uniqPush(hh,gh);
    }else if(cfgPattern===12){ // OPEN HAT
        hh=[0,2,4,6,8,10,12,14]; oh=[2,6,10,14];
        if(cfgStyle===9||cfgStyle===10)k=[0,4,8,12];
    }else if(cfgPattern===13){ // RIDE
        rd=[0,2,4,6,8,10,12,14]; hh=[4,12]; oh=[];
    }else if(cfgPattern===14){ // TOM GROOVE
        hh=[0,2,4,6,8,10,12,14];
        ghost=ghost.concat([7,15]);
    }else if(cfgPattern===15){ // FILL HEAVY
        for(var fh=0;fh<16;fh++)uniqPush(hh,fh);
        uniqPush(k,14); ghost=ghost.concat([7,11]);
    }else if(cfgPattern===16){ // VERSE
        ghost=[]; oh=[];
        if(cfgStyle===9||cfgStyle===10){k=[0,4,8,12];sn=[4,12];hh=[0,2,4,6,8,10,12,14];}
        else if(cfgStyle===12){k=[8];sn=[8];hh=[0,2,4,6,8,10,12,14];}
        else if(cfgStyle===7||cfgStyle===8){rd=[0,3,6,8,11,14];hh=[4,12];}
        else{k=[0,8,10];sn=[4,12];hh=[0,2,4,6,8,10,12,14];}
    }else if(cfgPattern===17){ // CHORUS
        [2,6,10,14].forEach(function(x){uniqPush(k,x);});
        for(var ch=0;ch<16;ch++)uniqPush(hh,ch);
        if(cfgStyle===9||cfgStyle===10)oh=[2,6,10,14]; else {uniqPush(oh,7);uniqPush(oh,15);}
    }else if(cfgPattern===18){ // INTRO
        ghost=[]; oh=[]; rd=[];
        if((bar%4)<2){k=[0,8];sn=(bar%4===0)?[]:[12];hh=[0,4,8,12];}
        else {hh=[0,2,4,6,8,10,12,14];}
    }else if(cfgPattern===19){ // TURNAROUND
        hh=[0,2,4,6,8,10,12,14];
        if((bar%4)===3){k=[0,8,11,14];sn=[4,12,15];ghost=[10,13];}
    }else if(cfgPattern===20){ // KICK BUSY
        [1,3,6,7,10,11,14,15].forEach(function(x){uniqPush(k,x);});
        hh=[0,2,4,6,8,10,12,14];
    }else if(cfgPattern===21){ // SNARE BUSY
        ghost=ghost.concat([1,2,3,6,7,9,10,11,14,15]);
        sn=sn.concat([6,14]);
        hh=[0,2,4,6,8,10,12,14];
    }else if(cfgPattern===22){ // HAT 16TH
        hh=[];for(var h16=0;h16<16;h16++)hh.push(h16);
        if(cfgStyle===9||cfgStyle===10){oh=[6,14];}
    }else if(cfgPattern===23){ // BREAKDOWN
        ghost=[];oh=[];rd=[];
        if(cfgStyle===9||cfgStyle===10){k=[0,8];sn=[];hh=[0,4,8,12];}
        else{k=[0,8];sn=[12];hh=[0,4,8,12];}
    }else if(cfgPattern===24){ // PULSE
        k=[0,4,8,12];sn=[4,12];hh=[0,2,4,6,8,10,12,14];
    }else if(cfgPattern===25){ // OFFBEAT HAT
        hh=[0,4,8,12];oh=[2,6,10,14];
        if(cfgStyle===9||cfgStyle===10)k=[0,4,8,12];
    }else if(cfgPattern===26){ // TRIPLET DRIVE
        k=[0,6,8,14];sn=[4,12];hh=[0,3,6,8,11,14];rd=(cfgStyle===7||cfgStyle===8)?hh.slice(0):[];
    }else if(cfgPattern===27){ // SHUFFLE DRIVE
        k=[0,3,8,11,14];sn=[4,12];hh=[0,3,4,7,8,11,12,15];oh=[7,15];
    }else if(cfgPattern===28){ // BUILD UP
        k=[0,4,8,12];sn=[4,12];hh=[];
        for(var bu=0;bu<16;bu++)hh.push(bu);
        ghost=[10,11,13,14,15];
    }else if(cfgPattern===29){ // DROP
        k=[0,4,8,12];sn=[4,12];hh=[0,2,4,6,8,10,12,14];oh=[2,6,10,14];
        rd=[];
    }else if(cfgPattern===30){ // TOM BREAK
        k=[0,8];sn=[4,12];hh=[0,4,8,12];ghost=[];
    }else if(cfgPattern===31){ // CYMBAL DRIVE
        k=[0,6,8,11,14];sn=[4,12];hh=[];oh=[7,15];rd=[0,2,4,6,8,10,12,14];
    }else if(cfgPattern===32){ // SIDE STICK
        k=[0,8,10];sn=[4,12];hh=[0,2,4,6,8,10,12,14];ghost=[3,11];
    }else if(cfgPattern===33){ // CRASH RIDE
        k=[0,4,8,12];sn=[4,12];hh=[];oh=[6,14];rd=[0,2,4,6,8,10,12,14];
    }else if(cfgPattern===34){ // BROKEN BEAT
        k=[0,3,7,10,14];sn=[4,9,12,15];hh=[0,2,5,6,8,11,13,14];ghost=[7,10];
    }else if(cfgPattern===35){ // HALF-TIME SHUFFLE
        k=[0,6,12];sn=[8];hh=[0,3,4,7,8,11,12,15];ghost=[7,15];
    }else if(cfgPattern===36){ // ROLL BUILD
        k=[0,4,8,12];sn=[4,12];hh=[0,2,4,6,8,10,12,14];ghost=[10,11,13,14,15];
    }else if(cfgPattern===37){ // KICK & HAT
        k=[0,3,6,8,11,14];sn=[4,12];hh=[0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15];
    }else if(cfgPattern===38){ // SNARE GHOST 16
        k=[0,8,10];sn=[4,12];hh=[0,2,4,6,8,10,12,14];ghost=[1,2,3,6,7,9,10,11,13,14,15];
    }else if(cfgPattern===39){ // PHRASE END
        k=[0,8,10];sn=[4,12];hh=[0,2,4,6,8,10,12,14];
        if((bar%4)===3){k=[0,8,11,14];sn=[4,12,15];ghost=[10,13,14];}
    }

    if(cfgIntensity<30){hh=hh.filter(function(x){return x%4===0;});k=k.filter(function(x){return x===0||x===8;});ghost=[];}
    if(cfgIntensity>72){uniqPush(k,15);if(cfgStyle<9)uniqPush(hh,15);}
    // Musical cymbal accents and extended pattern voices.
    if(n===0 && bar>0 && (bar%4)===0 && cfgIntensity>=50)emit('crash',104+Math.round(cfgIntensity*0.18),280);
    if((cfgPattern===5||cfgPattern===13) && (cfgStyle===0||cfgStyle===1||cfgStyle===7||cfgStyle===8) && (n%4)===0)emit('ride',86,140);
    if(cfgPattern===14){ // TOM GROOVE
        if(n===6)emit('lowtom',88,90);
        else if(n===10)emit('midtom',94,90);
        else if(n===14)emit('hightom',102,100);
    }
    if(cfgPattern===15){ // FILL HEAVY: short phrase-ending fills every other bar
        if((bar%2)===1 && n>=12){
            if(n===12)emit('snare',92,70);
            else if(n===13)emit('lowtom',96,85);
            else if(n===14)emit('midtom',102,90);
            else if(n===15)emit('hightom',112,100);
        }
        if(n===0 && bar>0 && (bar%2)===0)emit('crash',118,320);
    }
    if(cfgPattern===17 && n===0)emit('crash',116,300); // CHORUS
    if(cfgPattern===19 && (bar%4)===3){                 // TURNAROUND
        if(n===12)emit('lowtom',90,85);
        else if(n===13)emit('midtom',98,90);
        else if(n===14)emit('hightom',106,95);
        else if(n===15)emit('snare',116,80);
    }
    if(cfgPattern===28 && n>=12){ // BUILD UP
        if(n===12)emit('snare',92,55);
        else if(n===13)emit('snare',98,55);
        else if(n===14)emit('snare',106,55);
        else if(n===15)emit('snare',118,55);
    }
    if(cfgPattern===29 && n===0)emit('crash',122,340); // DROP
    if(cfgPattern===30){ // TOM BREAK
        if(n===2)emit('lowtom',88,80);
        else if(n===6)emit('midtom',96,85);
        else if(n===10)emit('hightom',104,90);
        else if(n===14){emit('midtom',106,85);emit('hightom',112,90);}
    }
    if(cfgPattern===31 && n===0 && (bar%2)===0)emit('crash',114,280);
    if(cfgPattern===33 && n===0)emit('crash',118,360); // CRASH RIDE
    if(cfgPattern===36 && n>=12){ // ROLL BUILD
        emit('snare',clamp(88+(n-12)*9,1,127),55);
        if(n===15)emit('crash',122,380);
    }
    if(cfgPattern===39 && (bar%4)===3){ // PHRASE END
        if(n===12)emit('lowtom',94,85);
        else if(n===13)emit('midtom',102,90);
        else if(n===14)emit('hightom',110,95);
        else if(n===15){emit('snare',120,70);emit('crash',124,420);}
    }

    if(has(k,n))emit('kick',112,85);
    if(has(sn,n))emit('snare',108,90);
    if(has(ghost,n)&&!has(sn,n))emit('snare',58,55);
    if(has(rd,n))emit('ride',82,140);
    if(has(hh,n)&&!has(oh,n))emit('chh',cfgStyle===6||cfgStyle===18?78:72,45);
    if(has(oh,n))emit('ohh',82,180);
}
function autoFillType(){
    if(cfgFillType>0)return cfgFillType;
    if(cfgStyle===9||cfgStyle===10||cfgStyle===24||cfgStyle===31)return 4; // electronic dance
    if(cfgStyle===7||cfgStyle===8||cfgStyle===33)return 1;                // jazz / blues / second line
    if((cfgStyle>=13&&cfgStyle<=18)||cfgStyle===21||cfgStyle===22||cfgStyle===32||cfgStyle===34)return 9; // latin/afro
    if(cfgStyle===12)return 7;                                     // reggae tom sweep
    if(cfgStyle===26||cfgStyle===27||cfgStyle===30)return 10;      // metal/punk/dnb = big ending
    if(cfgStyle===28||cfgStyle===29)return 6;                      // trap/breakbeat = kick+snare
    if(cfgStyle===35)return 11;                                    // ballad minimal
    return 3;
}
function doFill(s,spb){
    var len=Math.min(spb,Math.max(4,subdivPerQuarter()));
    var start=Math.max(0,spb-len);
    var i=s-start;
    if(i<0)return;
    var t=autoFillType();
    var frac=(len<=1)?1:(i/(len-1));
    var v=Math.round(88+frac*30);

    if(t===1){ // SNARE ROLL
        emit('snare',v,55);
        if(i===len-1)emit('hightom',106,80);
    }else if(t===2){ // TOM RUN
        if(frac<0.34)emit('lowtom',v,85);
        else if(frac<0.67)emit('midtom',v,85);
        else emit('hightom',v,90);
        if(i===len-1)emit('snare',116,65);
    }else if(t===3){ // MIXED
        var q=i%4;
        if(q===0)emit('snare',v,55);
        else if(q===1)emit('lowtom',v,80);
        else if(q===2)emit('midtom',v,80);
        else emit('hightom',v,90);
    }else if(t===4){ // ELECTRO
        if((i%2)===0)emit('snare',v,55); else emit('kick',clamp(v+2,1,127),70);
        emit((i===len-1)?'ohh':'chh',clamp(v-12,1,127),70);
    }else if(t===5){ // CYMBAL
        emit('ride',clamp(v-8,1,127),100);
        if((i%2)===0)emit('midtom',v,80); else emit('snare',v,55);
        if(i===len-1){emit('ohh',116,150);emit('crash',124,420);}
    }else if(t===6){ // KICK + SNARE
        if((i%2)===0)emit('kick',clamp(v+4,1,127),70); else emit('snare',v,58);
        if(i===len-1)emit('crash',120,360);
    }else if(t===7){ // TOM SWEEP
        if(frac<0.25)emit('lowtom',v,85);
        else if(frac<0.5)emit('midtom',v,85);
        else if(frac<0.75)emit('hightom',v,90);
        else {emit('snare',v,60);if(i===len-1)emit('crash',122,390);}
    }else if(t===8){ // TRIPLET FILL
        var tri=i%3;
        if(tri===0)emit('snare',v,55);
        else if(tri===1)emit('midtom',v,80);
        else emit('hightom',v,85);
        if(i===len-1)emit('crash',120,380);
    }else if(t===9){ // LATIN FILL
        if((i%4)===0)emit('lowtom',v,75);
        else if((i%4)===1)emit('snare',clamp(v-6,1,127),52);
        else if((i%4)===2)emit('midtom',v,78);
        else emit('hightom',v,80);
        if(i===len-1)emit('ride',116,140);
    }else if(t===10){ // BIG ENDING
        emit((i%2)===0?'kick':'snare',v,65);
        if(i>=len-3)emit(i===len-1?'crash':'ride',clamp(v+6,1,127),180);
        if(i===len-1)emit('crash',127,520);
    }else{ // MINIMAL
        if(i===0)emit('snare',v,60);
        if(i===len-2)emit('midtom',clamp(v+6,1,127),80);
        if(i===len-1)emit('crash',112,300);
    }
}
function practiceBaseVel(){return Math.round(58+cfgIntensity*0.42);}
function practiceBackbeat(beat,totalBeats){
    // Familiar practice backbeat. 4/4 = beats 2 & 4; 3/4 = beats 2 & 3.
    if(totalBeats>=4)return (beat===1||beat===3);
    if(totalBeats===3)return (beat===1||beat===2);
    if(totalBeats===2)return beat===1;
    return false;
}
function practiceKickBeat(beat,totalBeats){
    if(totalBeats>=4)return (beat===0||beat===2);
    return beat===0;
}
function practicePattern(s,spb){
    // STYLE × PATTERN × RHYTHM generator.  Non-GROOVE note-value modes now
    // preserve the selected musical style instead of falling back to one generic beat.
    var n=subdivPerQuarter(),local=s%n,base=practiceBaseVel();
    var m=meterTable[cfgMeter]||[4,4];
    var qBeats=Math.max(1,Math.round(m[0]*(4.0/m[1])));
    var beat=Math.floor(s/n)%qBeats;
    var back=practiceBackbeat(beat,qBeats), kickBeat=practiceKickBeat(beat,qBeats);
    var accent=clamp(base+12,1,127), soft=clamp(base-13,1,127);
    var electronic=(cfgStyle===9||cfgStyle===10||cfgStyle===24||cfgStyle===28||cfgStyle===30||cfgStyle===31);
    var jazz=(cfgStyle===5||cfgStyle===7||cfgStyle===8||cfgStyle===33);
    var reggae=(cfgStyle===12);
    var latin=(cfgStyle>=13&&cfgStyle<=18)||(cfgStyle===21||cfgStyle===22)||(cfgStyle===32)||(cfgStyle===34);
    var waltz=(cfgStyle===19);
    var march=(cfgStyle===20||cfgStyle===23);
    var syncStyle=(cfgStyle===2||cfgStyle===6||cfgStyle===18||cfgStyle===25||cfgStyle===29||cfgStyle===32);
    var sparse=(cfgPattern===6), drive=(cfgPattern===2), half=(cfgPattern===3), sync=(cfgPattern===4), busy=(cfgPattern===5), breaks=(cfgPattern===7), alt=(cfgPattern===1);
    var fourFloor=(cfgPattern===8), backbeatPat=(cfgPattern===9), doubleTime=(cfgPattern===10), ghostPat=(cfgPattern===11);
    var openHatPat=(cfgPattern===12), ridePat=(cfgPattern===13), tomGroove=(cfgPattern===14), fillHeavy=(cfgPattern===15);
    var versePat=(cfgPattern===16), chorusPat=(cfgPattern===17), introPat=(cfgPattern===18), turnaroundPat=(cfgPattern===19);
    var kickBusy=(cfgPattern===20), snareBusy=(cfgPattern===21), hat16Pat=(cfgPattern===22), breakdownPat=(cfgPattern===23);
    var pulsePat=(cfgPattern===24), offbeatHatPat=(cfgPattern===25), tripletDrivePat=(cfgPattern===26), shuffleDrivePat=(cfgPattern===27);
    var buildUpPat=(cfgPattern===28), dropPat=(cfgPattern===29), tomBreakPat=(cfgPattern===30), cymbalDrivePat=(cfgPattern===31);

    if(s===0 && cfgIntensity>58 && !sparse)emit('crash',clamp(base+25,1,127),180);

    // BAR ONLY
    if(cfgRhythm===1){if(s===0){emit('kick',clamp(base+26,1,127),100);if(jazz)emit('ride',accent,120);}return;}

    // Main beat voices carry the selected STYLE.
    if(local===0){
        if(electronic){
            emit('kick',clamp(base+27,1,127),95);
            if(back)emit('snare',clamp(base+22,1,127),90);
        }else if(reggae){
            var one=(qBeats>=4)?2:Math.floor(qBeats/2);
            if(beat===one){emit('kick',clamp(base+22,1,127),92);emit('snare',clamp(base+21,1,127),92);}
        }else if(waltz){
            if(beat===0)emit('kick',clamp(base+24,1,127),92); else emit('snare',clamp(base+10,1,127),72);
        }else if(latin){
            if(beat===0 || beat===Math.floor(qBeats/2))emit('kick',clamp(base+20,1,127),82);
            if((beat%2)===1)emit('snare',clamp(base+12,1,127),70);
        }else if(march){
            if(beat===0 || beat===Math.floor(qBeats/2))emit('kick',clamp(base+22,1,127),88);
            else emit('snare',clamp(base+18,1,127),80);
        }else if(jazz){
            if(beat===0 && cfgIntensity>45)emit('kick',clamp(base+10,1,127),70);
            if(back && cfgIntensity>55)emit('snare',clamp(base-3,1,127),66);
        }else{
            var hb=Math.floor(qBeats/2);
            if(half){ if(beat===0)emit('kick',clamp(base+25,1,127),92); if(beat===hb)emit('snare',clamp(base+25,1,127),96); }
            else { if(kickBeat)emit('kick',clamp(base+24,1,127),90); if(back)emit('snare',clamp(base+22,1,127),90); }
        }
    }

    // Extra playable pattern families.
    if(local===0 && fourFloor)emit('kick',clamp(base+25,1,127),92);
    if(local===0 && backbeatPat){
        if(beat===0||beat===Math.floor(qBeats/2))emit('kick',clamp(base+20,1,127),86);
        if(back)emit('snare',clamp(base+22,1,127),90);
    }
    if(doubleTime && n>1 && local===Math.floor(n/2)){
        emit('snare',clamp(base+8,1,127),60);
        if((beat%2)===0)emit('kick',clamp(base-5,1,127),55);
    }
    if(ghostPat && n>1 && local===n-1 && !back)emit('snare',clamp(base-20,1,127),40);

    // New release-pattern layers.
    if(local===0 && versePat && !electronic){
        if(beat===0||beat===Math.floor(qBeats/2))emit('kick',clamp(base+18,1,127),84);
    }
    if(local===0 && chorusPat){
        emit('kick',clamp(base+24,1,127),92);
        if(beat===0)emit('crash',clamp(base+30,1,127),180);
    }
    if(introPat && local===0 && beat===0)emit('kick',clamp(base+12,1,127),75);
    if(kickBusy && n>1 && (local===1||local===n-1))emit('kick',clamp(base-2,1,127),58);
    if(snareBusy && n>1 && local===n-1 && !back)emit('snare',clamp(base-16,1,127),42);
    if(pulsePat && local===0)emit('kick',clamp(base+24,1,127),90);
    if(offbeatHatPat && n>1 && local===Math.floor(n/2))emit('ohh',clamp(base+8,1,127),110);
    if(tripletDrivePat && n>=3 && local===n-1){emit('kick',clamp(base+2,1,127),64);emit('chh',base,50);}
    if(shuffleDrivePat && n>=3 && local===n-1)emit('ohh',clamp(base+6,1,127),105);
    if(buildUpPat && n>1 && beat===qBeats-1)emit('snare',clamp(base+local*5,1,127),48);
    if(dropPat && local===0){emit('kick',clamp(base+28,1,127),96);if(beat===0)emit('crash',clamp(base+30,1,127),200);}
    if(tomBreakPat && n>1){
        if(local===Math.max(1,n-2))emit('lowtom',clamp(base+5,1,127),75);
        if(local===n-1)emit((beat%2)?'hightom':'midtom',clamp(base+12,1,127),82);
    }
    if(cymbalDrivePat)emit('ride',local===0?accent:base,95);
    if(breakdownPat && local===0 && beat!==0 && beat!==Math.floor(qBeats/2)){
        // keep the breakdown sparse; main voices above remain the anchor
    }

    // Decide which subdivision strokes should be audible.
    var subOn=false;
    if(cfgRhythm===2)subOn=(local===0);                       // quarter
    else if(cfgRhythm===3)subOn=true;                        // eighth
    else if(cfgRhythm===4)subOn=(local===1);                 // eighth offbeat
    else if(cfgRhythm===5)subOn=true;                        // triplet
    else if(cfgRhythm===6)subOn=true;                        // sixteenth
    else if(cfgRhythm===7)subOn=(local===1||local===3);      // 16th offbeat
    else if(cfgRhythm>=8&&cfgRhythm<=12)subOn=true;          // tuplets
    else if(cfgRhythm===13)subOn=(local===0||local===2);     // shuffle

    if(subOn && !sparse){
        if(ridePat || jazz)emit('ride',local===0?accent:base,100);
        else if(openHatPat && n>1 && local===n-1)emit('ohh',clamp(base+10,1,127),125);
        else if(hat16Pat)emit('chh',local===0?accent:(local%2?soft:base),42);
        else if(electronic && local>0 && local===Math.floor(n/2))emit('ohh',clamp(base+8,1,127),110);
        else if(reggae && local===n-1)emit('ohh',clamp(base+8,1,127),90);
        else emit('chh',local===0?accent:(local===n-1?base:soft),42);
    }else if(subOn && sparse && local===0){
        if(jazz)emit('ride',accent,100); else emit('chh',accent,48);
    }

    // Pattern preset content layered over the style.
    if(n>1 && local===n-1){
        if(sync || busy || syncStyle){if((beat%2)===0)emit('kick',clamp(base-4,1,127),58);}
        if(busy && back)emit('snare',clamp(base-20,1,127),42);
        if(alt && !back && (beat%2)===1)emit('kick',clamp(base-8,1,127),55);
        if(latin && cfgIntensity>55)emit('lowtom',clamp(base-8,1,127),58);
    }
    if(drive && n>1 && local===Math.max(1,n-2) && !back)emit('kick',clamp(base-7,1,127),55);
    if(breaks && s>=Math.max(0,spb-n)){
        if(local===0)emit('snare',clamp(base+10,1,127),70);
        else if(local===Math.floor(n/2))emit('lowtom',clamp(base+12,1,127),80);
        else if(local===n-1)emit('hightom',clamp(base+18,1,127),90);
    }
    if(tomGroove && n>1){
        if(local===Math.max(1,n-2) && (beat%2)===0)emit('lowtom',clamp(base+2,1,127),75);
        if(local===n-1 && (beat%2)===1)emit((beat%4)===1?'midtom':'hightom',clamp(base+10,1,127),82);
    }
    if(fillHeavy && beat===qBeats-1){
        if(local===0)emit('snare',clamp(base+10,1,127),70);
        else if(local===Math.floor(n/3))emit('lowtom',clamp(base+12,1,127),80);
        else if(local===Math.floor((2*n)/3))emit('midtom',clamp(base+16,1,127),86);
        else if(local===n-1)emit('hightom',clamp(base+22,1,127),94);
    }
    if(turnaroundPat && beat===qBeats-1){
        if(local===0)emit('snare',clamp(base+8,1,127),68);
        else if(local===Math.max(1,n-2))emit('midtom',clamp(base+10,1,127),80);
        else if(local===n-1)emit('hightom',clamp(base+18,1,127),92);
    }
}

function metronomePattern(s,spb){
    var n=subdivPerQuarter(),local=s%n;
    var m=meterTable[cfgMeter]||[4,4];
    var qBeats=Math.max(1,Math.round(m[0]*(4.0/m[1])));
    var beat=Math.floor(s/n)%qBeats;
    var base=clamp(Math.round(58+cfgIntensity*0.42),45,108);
    var beatVel=clamp(base+14,1,127);
    var subVel=clamp(base-12,1,127);

    // GROOVE in metronome mode behaves as a conventional quarter-note click.
    if(cfgRhythm===0){
        if(local===0)emitMetro(s===0,s===0?122:beatVel);
        return;
    }
    // One accent at the beginning of every bar.
    if(cfgRhythm===1){
        if(s===0)emitMetro(true,122);
        return;
    }
    // Quarter notes.
    if(cfgRhythm===2){
        if(local===0)emitMetro(s===0,s===0?122:beatVel);
        return;
    }
    // Straight eighth notes.
    if(cfgRhythm===3){
        if(local===0)emitMetro(s===0,s===0?122:beatVel);
        else emitMetro(false,subVel);
        return;
    }
    // Eighth-note offbeats: bar accent + only the "&" clicks.
    if(cfgRhythm===4){
        if(s===0)emitMetro(true,122);
        else if(local===1)emitMetro(false,beatVel);
        return;
    }
    // Triplets: true even 3-part click. All three subdivisions sound;
    // only the beat gets a small accent. No swing or timing humanize is applied.
    if(cfgRhythm===5){
        if(local===0)emitMetro(s===0,s===0?122:beatVel);
        else emitMetro(false,clamp(subVel+6,1,127));
        return;
    }
    // Sixteenths.
    if(cfgRhythm===6){
        if(local===0)emitMetro(s===0,s===0?122:beatVel);
        else emitMetro(false,subVel);
        return;
    }
    // Sixteenth-note offbeats: e + a only, plus bar accent.
    if(cfgRhythm===7){
        if(s===0)emitMetro(true,122);
        else if(local===1||local===3)emitMetro(false,beatVel);
        return;
    }
    // 5- through 9-tuplets.
    if(cfgRhythm>=8&&cfgRhythm<=12){
        if(local===0)emitMetro(s===0,s===0?122:beatVel);
        else emitMetro(false,subVel);
        return;
    }
    // Shuffle: first and third notes of the triplet grid.
    if(cfgRhythm===13){
        if(local===0)emitMetro(s===0,s===0?122:beatVel);
        else if(local===2)emitMetro(false,subVel);
        return;
    }
}


var seed, strokes, elapsed, mapping;
function randomUnit() {
    seed = (Math.imul(seed, 1664525) + 1013904223) >>> 0;
    return seed / 4294967296;
}
function emit(part, base, gate) {
    var velocity = clamp(Math.round(base + (randomUnit()*2-1)*cfgHumanize),1,127);
    strokes.push([elapsed, mapping[partNo[part]], velocity, gate || 75]);
}
function emitMetro(accent, velocity) {
    strokes.push([elapsed, mapping[accent ? 9 : 10], Math.round(velocity), 42]);
}
// Normalize each bar to host ticks so swing and timing humanisation cannot accumulate drift.
function makePractice(settings, bars) {
    cfgStyle=settings.style; cfgPattern=settings.pattern; cfgRhythm=settings.division;
    cfgMode=settings.mode; cfgFill=settings.fill; cfgFillType=settings.fillType;
    cfgIntensity=settings.intensity; cfgSwing=settings.swing; cfgHumanize=settings.human;
    mapping=settings.map;
    var result=[];
    for (var i=0;i<bars.length;i++) {
        var bar=bars[i], beats=bar.n, unit=bar.d;
        cfgMeter=0; meterTable[0]=[beats,unit]; cfgManualBpm=bar.bpm;
        var count=stepsPerBar(), fillRate=fillEvery(), barIndex=bar.number-1;
        seed=(bar.number*2654435761)>>>0;
        elapsed=0; strokes=[];
        for (var s=0;s<count;s++) {
            if(cfgMode!==1) {
                if(s===0 && fillRate && barIndex>0 && barIndex%fillRate===0) emit('crash',118,320);
                if(fillRate && (barIndex+1)%fillRate===0 && s>=count-Math.min(count,Math.max(4,subdivPerQuarter()))) doFill(s,count);
                else if(cfgRhythm===0) normalGroove(s,count,barIndex);
                else practicePattern(s,count);
            }
            if(cfgMode!==0) metronomePattern(s,count);
            elapsed+=intervalFor(s);
        }
        var ticks=bar.end-bar.at, nominalMs=60000*beats*4/(unit*bar.bpm);
        for (var j=0;j<strokes.length;j++) {
            var h=strokes[j], at=bar.at+Math.min(ticks-1,Math.round(h[0]*ticks/elapsed));
            result.push([at,Math.min(bar.end,at+Math.max(1,Math.round(h[3]*ticks/nominalMs))),h[1],h[2]]);
        }
    }
    return result;
}
