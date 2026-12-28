#!/usr/bin/env python3
"""Schreibt data/musik.json: Stile und Lieder, mit Harmonieprüfung. Aufruf: python3 tools/noten.py"""
import json,sys
import os
f=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','data','musik.json'); alt=json.load(open(f))
SL,LI=alt["schlaflied"],alt["lied"]
def st(takt,*sp,**k): return dict(takt=takt,**k,spuren=[list(s) for s in sp])
I,W,K,H,X="immer","weg","kampf","hitze","kraft"
KR=[("bongo",X,.42,-.35,"xoxxoxxoxoxxoxxo"),("rassel",X,.3,.4,"xoxoxoxoxoxoxoxo"),("klatsch",X,.4,.1,"....x.......x.x.")]
KR6=[("bongo",X,.42,-.35,"xoxxoxxoxxox"),("rassel",X,.3,.4,"xoxoxoxoxoxo")]
S={}
S["glockenwiege"]=st(8,("spieluhr",I,.25,-.25,"0.......2.......",dict(ab=48)),("spieluhr",I,.2,0,"....1.......1...",dict(ab=55)))
S["wiege"]=st(6,("spieluhr",I,.25,-.25,"0...........",dict(ab=48)),("spieluhr",I,.22,0,"....1...2...",dict(ab=55)))
S["dorf"]=st(8,
 ("kick",I,.62,0,"x......xx.......|x......x..x....."),
 ("rand",I,.34,.1,"....x.......x...",dict(f8="....x.......x.xo",still=True)),
 ("rassel",I,.16,.4,"o.xoo.xoo.xoo.xo",dict(still=True)),
 ("bass",I,.62,-.05,"0..0..5.0...6.n.|0..0..5.8..5..n.",dict(ab=31,bass=True)),
 ("gitarre",I,.24,.3,"..x..x....x..x..",dict(ab=57,still=True)),
 ("banjo",I,.17,-.35,"0.1.2.1.3.2.1.2.",dict(ab=57)))
S["pop"]=st(8,
 ("kick",I,.80,0,"x.....x.x.x.....|x.....x...x..x..",dict(f8="x.......x.......",still=True)),
 ("snare",I,.56,.04,"....x..o....x..o|....x..o.o..x...",dict(f4="....x..o....x.xx",f8="x.xxx.xx........")),
 ("snare",K,.22,.04,"................",dict(f8="........hhmmtttt")),
 ("hut",W,.17,.35,"x.o.x.o.x.o.x.o.|x.o.x.o.x.o.x.O."),
 ("hut",K,.20,.35,"xoxoxoxoxoxoxoxo|xoxoxoxoxoxoxoO."),
 ("rassel",I,.13,-.4,"o.xoo.xoo.xoo.xo",dict(still=True)),
 ("klatsch",I,.3,-.1,"....x.......x...",dict(teile="D",still=True)),
 ("bass",I,.70,-.04,"0..0..0.5..5..6n|0..0..0.0..5.8.n",dict(ab=28,bass=True,still=True)),
 ("gitarre",I,.22,.35,"x..x..x...x.x...|x..x..x.x..x..x.",dict(ab=55)),
 ("geigen",W,.15,-.35,"0.2.1.2.0.2.1.2.",dict(ab=55,teile="BC")),
 ("chug",K,.34,-.3,"g.ggg.gg..g.g.g.",dict(ab=40)),
 ("kraft",K,.26,-.25,"g_____g_______g_|g_____g___g_____",dict(ab=40)),
 ("geigen",K,.21,.3,"0120120123210120|0120120120123454",dict(ab=60)),
 ("posaun",K,.24,.2,"x..x............|......x...x.x...",dict(ab=50)),
 ("tromp",H,.26,-.2,"x..x..x.........|......x..x..x.x.",dict(ab=60)),
 ("tomt",H,.36,-.1,"x..x..x.x..x..x."),*KR)
def krimi():
    sp=[("kick",I,.72,0,"x.......x.....x.|x.....o.x.......",dict(still=True)),
 ("rand",W,.36,.1,"....x.......x...",dict(f8="....x.......x.x.")),
 ("snare",K,.50,.05,"....x..o..o.x..o",dict(f4="....x..o..o.x.xx",f8="x.x...x.x...x.xx")),
 ("ride",I,.20,.35,"x...x.x.x...x.x."),
 ("klatsch",I,.26,-.25,"....x.......x...",dict(still=True)),
 ("zupf",I,.72,-.04,"0...3...5...6...|8...5...3...n...",dict(ab=31,bass=True,still=True)),
 ("gitarre",I,.20,-.35,"......x.......x.|..x...........x.",dict(ab=57)),
 ("xylo",W,.12,.35,"0...2.1...0.2...",dict(ab=67,teile="B")),
 ("bass",K,.40,0,"0...3...5...6...|8...5...3...n...",dict(ab=31,bass=True)),
 ("celli",K,.27,-.3,"0.0.1.0.2.0.1.0.",dict(ab=45)),
 ("posaun",K,.26,.25,"......x.......x.|x.....x.........",dict(ab=50)),
 ("chug",K,.24,.3,"..g.g.....g.g...",dict(ab=40)),
 ("tromp",H,.26,-.2,"x.....x.......x.|......x...x.x...",dict(ab=60)),
 ("tomt",H,.34,-.2,"..x...x...x.x.x.")]
    return st(8,*sp,*KR,schwung8=.64)
S["krimi"]=krimi()
S["vulkan"]=st(8,
 ("kick",I,.72,0,"x..x..x...x.x...|x..x..x...x..x..",dict(f8="x...x...x.x.x...",still=True)),
 ("djembe",I,.34,-.25,"x.oxo.x.x.oxo.xo",dict(f8="x.oxx.xxx.xxxxxx")),
 ("conga",W,.26,.3,"..x..xx...x..xx.|..x..xx...x.x.x."),
 ("stampf",I,.4,.1,"....x.......x...",dict(still=True)),
 ("rassel",I,.14,.4,"x.xox.xox.xox.xo",dict(still=True)),
 ("bass",I,.70,-.04,"0..0..0.0..0..5.|0..0..0.5..8.5.n",dict(ab=28,bass=True,still=True)),
 ("marimba",I,.22,.3,"0..1..2.0..1..2.|0..1..2.3..2..1.",dict(ab=52)),
 ("gitarre",W,.18,-.35,"..x..x....x..x..",dict(ab=57)),
 ("snare",K,.46,.05,"....x..o....x..o",dict(f4="....x..o..o.x.xx",f8="x.xxx.xx.xxxx.xx")),
 ("hut",K,.20,.35,"xoxoxoxoxoxoxoxo|xoxoxoxoxoxoxoO."),
 ("chug",K,.30,.3,"g..g..g.g..g..g.",dict(ab=40)),
 ("celli",K,.24,-.3,"0.0.1.0.2.0.1.0.",dict(ab=45)),
 ("posaun",K,.26,.2,"x..x............|x..x..x...x.....",dict(ab=48)),
 ("tromp",H,.28,-.2,"x..x..x.........|......x..x..x.x.",dict(ab=60)),
 ("tomt",H,.36,-.1,"x..x..x.x..x.xxx"),*KR)
S["karawane"]=st(8,
 ("kick",I,.72,0,"x.......x.......|x.....x.x.......",dict(f8="x...x...x.x.x...",still=True)),
 ("djembe",I,.40,-.25,"x.o.o.oxx.o.o.oo|x.o.o.oxx.oxo.xo",dict(f8="x.oxx.xxx.xxxxxx",still=True)),
 ("conga",W,.26,.3,"..x...xx..x...x.|..x...xx..x.x.x."),
 ("schellen",I,.20,.4,"..x...x...x...x.",dict(still=True)),
 ("klatsch",I,.30,-.1,"....x..x....x...",dict(teile="BC",still=True)),
 ("bass",I,.70,-.04,"0..0..0.0..5..0.|0..0..0.0..6..5.",dict(ab=28,bass=True,still=True)),
 ("banjo",I,.20,.3,"0.1.2.1.0.12..1.|0.1.2.1.3.2.1.0.",dict(ab=52)),
 ("gitarre",W,.18,-.35,"x..x..x...x..x..",dict(ab=57)),
 ("snare",K,.46,.05,"....x..o....x..o",dict(f4="....x..o..o.x.xx",f8="x.xxx.xx.xxxx.xx")),
 ("hut",K,.20,.35,"xoxoxoxoxoxoxoxo|xoxoxoxoxoxoxoO."),
 ("chug",K,.30,.3,"g..g..g.g..g..g.",dict(ab=40)),
 ("geigen",K,.22,-.3,"0.0.1.0.2.0.1.0.|0.1.2.3.2.1.0.1.",dict(ab=57)),
 ("posaun",K,.26,.2,"x..x............|x..x..x...x.....",dict(ab=48)),
 ("tromp",H,.28,-.2,"x..x..x.........|......x..x..x.x.",dict(ab=60)),
 ("tomt",H,.36,-.1,"x..x..x.x..x.xxx"),*KR)
S["grotte"]=st(8,
 ("kick",I,.70,0,"x.....x.x.......|x.....x.x...x...",dict(f8="x...x...x.x.x.x.",still=True)),
 ("klave",I,.26,.3,"..x.......x..x..|..x....x..x.....",dict(still=True)),
 ("rand",I,.24,-.2,"....x.......x...",dict(f8="....x..x....x.xx",still=True)),
 ("rassel",I,.16,.4,"o.x.o.x.o.x.o.xo",dict(still=True)),
 ("bass",I,.68,-.04,"0..0..5...8..5..|0..0..5...3..5..",dict(ab=31,bass=True,still=True)),
 ("marimba",I,.24,-.3,"0.2.1.3.2.1.2.3.|0.1.2.3.2.3.1.2.",dict(ab=52)),
 ("zupf",W,.22,.3,"..x...x...x..x..",dict(ab=57)),
 ("glockspl",W,.12,.35,"......3.......2.|....3.......2...",dict(ab=67)),
 ("klatsch",I,.28,.1,"....x.......x...",dict(teile="BC",still=True)),
 ("snare",K,.46,.05,"....x.o.....x..o",dict(f4="....x.o..o..x.xx",f8="x.xx.xx.x.xxxxxx")),
 ("hut",K,.20,.35,"xoxoxoxoxoxoxoxo|xoxoxoxoxoxoxoO."),
 ("tomt",K,.28,-.2,"......x..x....x.|......x..x..x.x."),
 ("chug",K,.30,.3,"g..g..g.g..g..g.",dict(ab=40)),
 ("geigen",K,.22,-.3,"0.1.2.1.0.1.2.3.|3.2.1.0.1.2.1.0.",dict(ab=57)),
 ("posaun",K,.26,.2,"x..x..x.........|x..x..x...x.x...",dict(ab=48)),
 ("tromp",H,.28,-.2,"......x..x..x...|x..x......x.x.x.",dict(ab=60)),*KR)
# Donnerorchester: eins, zwei, drei auf der Pauke, und auf vier kracht das Becken
S["gewitter"]=st(8,
 ("pauke",I,.62,0,"0...0...0.......|0...0...0.0.....",dict(ab=38,still=True)),
 ("kick",I,.66,0,"x...x...x...x...|x...x...x.x.x...",dict(still=True)),
 ("crash",I,.20,.25,"............x..."),
 ("snare",I,.36,.05,"............x..o",dict(f4="........x.x.x.xx",f8="x.xxx.x.x.xxxxxx")),
 ("bass",I,.62,-.04,"0.0.0.0.0.0.8...|0.0.5.0.0.0.8.n.",dict(ab=31,bass=True,still=True)),
 ("zupf",I,.28,-.3,"0.2.1.2.0.2.4...|0.2.1.2.3.2.4.2.",dict(ab=50)),
 ("celli",W,.20,-.25,"0.0.0.0.0.0.1...",dict(ab=45,teile="AC")),
 ("glockspl",W,.12,.4,"............4.3.|............2.4.",dict(ab=74,teile="BC")),
 ("horn",W,.18,.2,"x.......x...x...",dict(ab=52,teile="B")),
 ("snare",K,.44,.05,"..o.x.o...o.x.oo",dict(f4="....x.o.x.o.x.xx",f8="x.xx.xx.x.xxxxxx")),
 ("hut",K,.20,.35,"xoxoxoxoxoxoxoxo|xoxoxoxoxoxoxoO."),
 ("tomt",K,.28,-.2,"x..x..x.......x.|x..x..x.x.x...x."),
 ("chug",K,.30,.3,"g.ggg.ggg.gg....",dict(ab=40)),
 ("celli",K,.26,-.3,"0.0.1.0.2.0.1.0.",dict(ab=45)),
 ("posaun",K,.28,.2,"x.....x.....x...|x..x..x.....x.x.",dict(ab=48)),
 ("tromp",H,.28,-.2,"x..x..x.....x...|x.x.x.x.....x.x.",dict(ab=62)),*KR)
# Hagelburg: ein höflicher Marsch. Vorn stolziert die Tuba, dahinter klopft die Trommel an die Tür
S["belagerung"]=st(8,
 ("kick",I,.66,0,"x...x...x...x...|x...x...x.x.x...",dict(still=True)),
 ("marsch",I,.34,.05,"x.xxx.x.x.xxx.xx|x.xxx.x.x.x.xxxx",dict(f8="x.xxx.x.xxxxxxxx",still=True)),
 ("tuba",I,.58,-.05,"0...5...0...5...|0...5...8.5.0.n.",dict(ab=31,bass=True,still=True)),
 ("zupf",I,.26,.3,"..x...x...x...x.",dict(ab=55,still=True)),
 ("glockspl",W,.12,.4,"4...3...2.......|........2.3.4...",dict(ab=74,teile="B")),
 ("xylo",W,.16,-.35,"0.0.1...0.0.2...",dict(ab=62,teile="AC")),
 ("horn",W,.18,.2,"x.......x...x...",dict(ab=52,teile="B")),
 ("snare",K,.44,.05,"....x..o....x.oo",dict(f4="....x..o.o..x.xx",f8="x.xx.xx.x.xxxxxx")),
 ("hut",K,.20,.35,"xoxoxoxoxoxoxoxo|xoxoxoxoxoxoxoO."),
 ("tomt",K,.28,-.2,"x..x..x.....x.x.|x..x..x.x.x.x.x."),
 ("chug",K,.30,.3,"g.g.g.gg..g.g.g.",dict(ab=40)),
 ("celli",K,.26,-.3,"0.0.1.0.2.0.1.0.",dict(ab=45)),
 ("posaun",K,.28,.2,"x.....x.x.......|x..x..x.....x.x.",dict(ab=48)),
 ("tromp",H,.28,-.2,"x..x..x.....x...|x.x.x.x.....x.x.",dict(ab=62)),*KR)
# Vogelzug: ein Walzer mit Flügelschlag. Eins ist der Schlag nach unten, zwei und drei tragen
S["schwinge"]=st(6,
 ("kick",I,.74,0,"x.........x.|x.....x.....",dict(f8="x...x...x...",still=True)),
 ("snare",I,.34,.05,"....o...x...|....o...x..o",dict(f4="....x...x.xx",f8="x.xxx.x.xxxx")),
 ("rassel",I,.20,.35,"..x.x.x.x.x.",dict(still=True)),
 ("bass",I,.66,-.04,"0.......5...|0.....5.8.n.",dict(ab=31,bass=True,still=True)),
 ("gitarre",I,.26,.3,"....x...x...|....x...x.x.",dict(ab=57)),
 ("zupf",I,.24,-.3,"0.1.2.3.2.1.|0.1.2.4.3.2.",dict(ab=55)),
 ("glockspl",W,.11,.4,"0...2...4...|4...3...2...",dict(ab=74,teile="BC")),
 ("horn",W,.18,.2,"x...........|x.......x...",dict(ab=52,teile="AB")),
 ("snare",K,.42,.05,"....x...x.o.",dict(f4="....x.o.x.xx",f8="xxx.xxx.xxxx")),
 ("hut",K,.20,.35,"x.x.x.x.x.x.|x.x.x.x.x.O."),
 ("tomt",K,.30,-.2,"x.......x.x.|x.....x.x.x."),
 ("chug",K,.30,.3,"g...g.g.g...",dict(ab=40)),
 ("celli",K,.26,-.3,"0.1.2.1.2.1.|0.1.2.3.2.1.",dict(ab=45)),
 ("posaun",K,.27,.2,"x.......x...|x...x...x.x.",dict(ab=48)),
 ("tromp",H,.28,-.2,"x...x...x.x.|x.x.x...x...",dict(ab=62)),*KR6)
# Das Auge des Sturms: die Geigen kreisen ohne Pause, der Bass geht dazu im Kreis
S["strudel"]=st(8,
 ("kick",I,.72,0,"x.....x.x...x...|x.....x...x.x...",dict(f8="x...x...x.x.x.x.",still=True)),
 ("snare",I,.36,.05,"....x.......x..o|....x..o....x...",dict(f4="....x.......x.xx",f8="x.xxx.xxx.xxxxxx")),
 ("rassel",I,.18,.4,"xoxoxoxoxoxoxoxo",dict(still=True)),
 ("bass",I,.66,-.04,"0..0..5.8..5..0.|0..0..5.8.5.0.n.",dict(ab=28,bass=True,still=True)),
 ("geigenl",I,.22,-.35,"0121232123212101|0123432123432121",dict(ab=55)),
 ("zupf",I,.20,.35,"0...2...1...2...",dict(ab=57,teile="AC")),
 ("glockspl",W,.13,.4,"2...4...3...1...|4...3...2...1...",dict(ab=74,teile="B")),
 ("horn",W,.18,.2,"x...............|x.......x.......",dict(ab=52,teile="B")),
 ("snare",K,.44,.05,"....x..o.o..x..o",dict(f4="....x..o.o..x.xx",f8="xxx.xxx.xxxxxxxx")),
 ("hut",K,.20,.35,"xoxoxoxoxoxoxoxo|xoxoxoxoxoxoxoO."),
 ("tomt",K,.30,-.2,"x..x..x...x.x...|x..x..x.x.x.x.x."),
 ("chug",K,.30,.3,"g.ggg.gg..g.g.g.",dict(ab=38)),
 ("celli",K,.26,-.3,"0.1.2.1.0.1.2.1.",dict(ab=43)),
 ("posaun",K,.28,.2,"x.......x..x....|x..x..x.....x...",dict(ab=46)),
 ("tromp",H,.28,-.2,"x..x..x...x.x...|x.x.x.x.....x.x.",dict(ab=60)),*KR)
S["wal"]=st(8,
 ("kick",I,.80,0,"x.....x.x.....x.|x.....x.x..x..x.",dict(f8="x...x...x.x.x.x.",still=True)),
 ("snare",I,.46,.05,"....x.......x..o",dict(f4="....x.......x.xx",f8="x.xxx.xxx.xxxxxx")),
 ("pauke",I,.40,0,"0.......0.0.....|0.......2...0...",dict(ab=38)),
 ("rassel",I,.16,.4,"o.xoo.xoo.xoo.xo",dict(still=True)),
 ("bass",I,.68,-.04,"0..0..0.5..5..0.|0..0..5.8..5..n.",dict(ab=28,bass=True,still=True)),
 ("geigen",I,.20,-.3,"0.1.2.1.3.2.1.2.",dict(ab=57)),
 ("horn",I,.22,.25,"x_______x_______",dict(ab=50,teile="BC")),
 ("glockspl",I,.13,.4,"0...1...2...3...|4...3...2...1...",dict(ab=74,teile="B")),
 ("hut",K,.20,.35,"xoxoxoxoxoxoxoxo|xoxoxoxoxoxoxoO."),
 ("tomt",K,.32,-.2,"x..x..x.x..x..x.|x..x..x.x.x.x.x."),
 ("chug",K,.28,.3,"g.ggg.gg..g.g.g.",dict(ab=38)),
 ("celli",K,.27,-.3,"0.012.012.012.01",dict(ab=45)),
 ("posaun",K,.28,.2,"x.......x..x....|x..x..x.x.......",dict(ab=46)),
 ("tromp",H,.28,-.2,"x.xxx...x.......|x..x..x.x.xxx.x.",dict(ab=62)),*KR)
S["himmel"]=st(8,
 ("kick",I,.74,0,"x...x...x...x...|x...x...x.x.x...",dict(f8="x...x...x.x.x.x.",still=True)),
 ("snare",I,.40,.05,"....x.......x..o",dict(f4="....x..o....x.xx",f8="x.xxx.x.x.xxxxxx")),
 ("schellen",I,.24,.35,"o.x.o.x.o.x.o.xo",dict(still=True)),
 ("hut",W,.15,-.35,"..x...x...x...xo"),
 ("bass",I,.68,-.04,"0..0..5.0..5..8.|0..0..5.8..5..n.",dict(ab=31,bass=True,still=True)),
 ("zupf",I,.26,-.3,"0.1.2.3.4.3.2.1.|0.2.1.3.2.4.3.2.",dict(ab=55)),
 ("glockspl",W,.12,.4,"4...3...2...3...|4.3.....2.3.4...",dict(ab=74,teile="AC")),
 ("gitarre",W,.20,.3,"x..x..x.x..x..x.",dict(ab=57,teile="BC")),
 ("klatsch",I,.28,.1,"....x.......x...|....x.......x.x.",dict(teile="BC",still=True)),
 ("snare",K,.46,.05,"....x..o.o..x..o",dict(f4="....x.o..o..x.xx",f8="x.xx.xx.x.xxxxxx")),
 ("hut",K,.20,.35,"xoxoxoxoxoxoxoxo|xoxoxoxoxoxoxoO."),
 ("tomt",K,.26,-.2,"......x..x....x.|......x..x..x.x."),
 ("chug",K,.30,.3,"g.gg..g.g.gg..g.",dict(ab=40)),
 ("celli",K,.24,-.3,"0.0.1.0.2.0.1.0.",dict(ab=45)),
 ("posaun",K,.26,.2,"x.....x...x.....|x..x..x...x.x...",dict(ab=48)),
 ("tromp",H,.28,-.2,"x..x..x...x.....|......x.x.x.x...",dict(ab=62)),*KR)
S["uhrwerk"]=st(8,
 ("kick",I,.74,0,"x.....x.x.......|x.....x.x...x...",dict(still=True)),
 ("snare",I,.46,.05,"....x..o....x.oo",dict(f4="....x..o..o.x.xx",f8="x.x.xxx.x.xxxxxx")),
 ("klave",I,.20,-.4,"x...o...x...o...",dict(still=True)),
 ("hut",W,.15,.35,"..x...x...x...x."),
 ("hut",K,.20,.35,"xoxoxoxoxoxoxoxo"),
 ("zupf",I,.72,-.04,"0..0..5.0...3.5.|0..0..5.8..5..n.",dict(ab=31,bass=True,still=True)),
 ("spieluhr",I,.12,.35,"0.1.2.3.2.1.0.1.",dict(ab=67,teile="A")),
 ("geigen",W,.13,-.3,"0.2.1.2.0.2.1.2.",dict(ab=55,teile="BC")),
 ("bass",K,.45,0,"0..0..5.0...3.5.|0..0..5.8..5..n.",dict(ab=31,bass=True)),
 ("celli",K,.27,-.3,"0.0.1.0.2.0.1.0.",dict(ab=45)),
 ("posaun",K,.26,.25,"x.....x.x.......|x.....x...x.x...",dict(ab=50)),
 ("chug",K,.28,-.3,"g.gg..g.g.gg..g.",dict(ab=40)),
 ("tromp",H,.28,-.2,"x..x..x.........|......x..x..x.x.",dict(ab=60)),
 ("tomt",H,.36,-.1,"x..x..x.x..x..x."),*KR)
S["ska"]=st(8,
 ("kick",I,.78,0,"x.......x.......|x.......x...x...",dict(still=True)),
 ("snare",I,.52,.05,"....x.......x..o",dict(f4="....x.......x.xx",f8="x.xxx.x.x.xx....")),
 ("snare",I,.40,.05,"................",dict(f8="............hmtt")),
 ("hut",I,.18,.35,"..x...x...x...x.|..x...x...x...O.",dict(still=True)),
 ("gitarre",I,.34,.3,"..x...x...x...x.",dict(ab=57,still=True)),
 ("akkord",I,.13,-.3,"..x...x...x...x.",dict(ab=55,teile="BC")),
 ("bass",I,.68,-.04,"0.0.3.3.5.5.6.5.|8.8.6.6.5.5.3.n.",dict(ab=28,bass=True)),
 ("tuba",I,.62,-.04,"0.......5.......|0.......5...n...",dict(ab=34,bass=True,teile="C",still=True)),
 ("glocke",K,.18,-.4,"x..x..x.x..x..x."),
 ("hut",K,.18,.35,"x.o.x.o.x.o.x.o."),
 ("chug",K,.28,-.3,"g...g.g.g...g.g.",dict(ab=40)),
 ("xylo",K,.15,.35,"3.2.1.2.3.2.4.2.",dict(ab=67)),
 ("posaun",K,.28,.2,"x..x......x.....|..x...x.x.......",dict(ab=50)),
 ("tromp",H,.28,-.2,"x..x......x.x...|x.x.x.....x.x.x.",dict(ab=62)),
 ("tomm",H,.34,-.2,"....x.xx....xxxx"),*KR)
S["galopp"]=st(8,
 ("kick",I,.72,0,"x...x...x...x...",dict(f8="x.......x.x.x...",still=True)),
 ("snare",I,.34,.05,"ooxoooxoooxoooxo",dict(f4="ooxoooxoooxoxxxx",f8="xxoxxoxxoxxoxxxx",still=True)),
 ("snare",K,.40,.05,"..x...x...x...x.",dict(f8="x..x..x..x..x.x.")),
 ("klave",W,.13,.4,"x.oxx.oxx.oxx.ox"),
 ("klave",K,.18,.4,"x.xxx.xxx.xxx.xx"),
 ("zupf",I,.72,-.04,"0...5...0...5.6n|0...5...8...5.n.",dict(ab=31,bass=True,still=True)),
 ("bass",K,.42,0,"0...5...0...5.6n|0...5...8...5.n.",dict(ab=31,bass=True)),
 ("banjo",I,.24,-.35,"0120120301201203|0120120345420120",dict(ab=55)),
 ("gitarre",I,.24,.35,"..x...x...x...x.",dict(ab=57)),
 ("celli",K,.26,-.25,"0.000.000.000.00",dict(ab=43)),
 ("posaun",K,.25,.2,"x.......x.......|x.......x..xx...",dict(ab=50)),
 ("tromp",H,.27,-.2,"x...x...x..xx...|....x.x.x...x.x.",dict(ab=62)),
 ("tomt",H,.34,-.2,"x.....x.x..x.xxx"),*KR)
S["kirmes"]=st(8,  # Drehorgel, Tuba und Schellen: hum-ta hum-ta
 ("kick",I,.70,0,"x...x...x...x...",dict(f8="x...x...x.x.x...",still=True)),
 ("snare",I,.36,.05,"..x...x...x...xo",dict(f4="..x...x...x.xxxx",f8="x.xxx.xxx.xxx...",still=True)),
 ("schellen",I,.16,.4,"..x...x...x...x."),
 ("klatsch",I,.30,-.1,"......x.......x.",dict(teile="BC")),
 ("tuba",I,.74,-.05,"0...5...0...5...|0...5...8...5.n.",dict(ab=31,bass=True,still=True)),
 ("akkord",I,.25,.3,"..x...x...x...x.",dict(ab=57)),
 ("xylo",I,.13,-.35,"0.1.2.1.3.2.1.2.",dict(ab=72,teile="B")),
 ("glockspl",I,.10,.35,"0...2...1...2...",dict(ab=76,teile="C")),
 ("posaun",I,.16,.2,"........x.x.x...",dict(ab=50,teile="A")),
 ("tromp",H,.27,-.2,"x...x...x..xx...",dict(ab=62)),*KR)
S["funk"]=st(8,
 ("kick",I,.82,0,"x..x..x...x..x..|x..x..x...x...x.",dict(f8="x..x..x.........",still=True)),
 ("snare",I,.54,.05,"....x..o.o..x..o",dict(f4="....x..o.o..x.xo",f8="....x..x.x.xx.xx")),
 ("hut",I,.17,.35,"x.xxx.xOx.xxx.x.|x.xxx.xxx.xOx.x."),
 ("bongo",I,.24,-.4,"..x..x....x.xo..|..x..xo...x.x.o.",dict(still=True)),
 ("guiro",I,.18,.4,"x.......x..x....",dict(still=True)),
 ("funk",I,.66,-.04,"0..8..7.0..05.7n|0..8..7.0.80..5n",dict(ab=24,bass=True,still=True)),
 ("gitarre",I,.22,.3,"..x..x.x..x..x..|..x..x.x.x..x.x.",dict(ab=57)),
 ("marimba",W,.16,-.3,"0..1..2.3..2..1.",dict(ab=60,teile="AB")),
 ("klatsch",K,.34,-.1,"....x.......x..."),
 ("chug",K,.28,-.3,"g..g..g...g..g..",dict(ab=40)),
 ("posaun",K,.27,.2,"x.....x.........|..........x..x..",dict(ab=50)),
 ("tromp",H,.28,-.2,"x..x..x...x.....|....x.xx..x..x..",dict(ab=62)),
 ("tomm",H,.34,-.2,"......xx....xxxx"),*KR,schwung16=.57)
S["wander"]=st(8,
 ("kick",I,.70,0,"x..x......x..x..|x..x......x.x...",dict(still=True)),
 ("rand",W,.34,.1,"....x.......x...",dict(f8="....x.......x.xx")),
 ("snare",K,.52,.05,"....x..o....x..o",dict(f4="....x..o....x.xx",f8="x..xx.xx........")),
 ("snare",K,.38,.05,"................",dict(f8="........hhmmtttt")),
 ("djembe",I,.40,-.3,"x.oxo.x.o.xox.oo|x.oxo.x.oxxox.xo",dict(still=True)),
 ("rassel",I,.15,.4,"o.x.o.x.o.x.o.xx"),
 ("zupf",I,.72,-.04,"0..0..5.7..7..5.|0..0..8.5..5..n.",dict(ab=31,bass=True,still=True)),
 ("bass",K,.42,0,"0..0..5.7..7..5.|0..0..8.5..5..n.",dict(ab=31,bass=True)),
 ("marimba",I,.26,.3,"0..2..3.2..1..2.|0..2..4.3..2..1.",dict(ab=57)),
 ("gitarre",I,.18,-.35,"....x..x....x...",dict(ab=57,teile="B")),
 ("geigen",K,.24,-.25,"0120120120123210|0120120121234543",dict(ab=57)),
 ("celli",K,.24,.25,"0..0..0.0..0..0.",dict(ab=43)),
 ("chug",K,.24,-.35,"g..g..g...g.g...",dict(ab=40)),
 ("posaun",H,.28,.2,"x..x..x.........|........x..x..x.",dict(ab=50)),
 ("tomt",H,.38,-.1,"x..x..x...x.x.x."),*KR)
S["marsch"]=st(8,
 ("kick",I,.78,0,"x.....x.x.......|x.....x.x...x...",dict(still=True)),
 ("marsch",I,.34,.1,"x.oxo.xox.oxo.xo|x.oxo.xox.xxooxx",dict(f4="x.oxo.xoxxoxxoxx",f8="xxoxxoxxxxoxxoxx",still=True)),
 ("tuba",I,.70,-.04,"0...5...0...5.4.|0..0..5.0...5.n.",dict(ab=34,bass=True)),
 ("horn",I,.24,.25,"..x...x...x...x.",dict(ab=52)),
 ("klatsch",I,.28,-.1,"....x.......x...",dict(teile="C",still=True)),
 ("snare",K,.34,.05,"x..x..m...h.m.t.|x..x..m.x.hhmmtt"),
 ("hut",K,.22,.35,"..x...x...x...O."),
 ("snare",K,.44,.05,"....x.......x..."),
 ("bass",K,.44,0,"0...5...0...5.4.|0..0..5.0...5.n.",dict(ab=28,bass=True)),
 ("chug",K,.26,-.3,"g.g.g.gg..g.g.gg",dict(ab=40)),
 ("posaun",K,.27,.2,"x..x..x.........|x..x..x.x...x...",dict(ab=50)),
 ("celli",K,.22,-.25,"0.012.0120120120",dict(ab=45)),
 ("tromp",H,.29,-.2,"x.xxx.x.........|x.xxx.x.x..x..x.",dict(ab=62)),
 ("tomt",H,.36,-.1,"x...x.x.x...xxxx"),*KR)
S["jig"]=st(6,
 ("kick",I,.74,0,"x.....x...x.|x.....x.....",dict(f8="x.....x.x.x.",still=True)),
 ("rahmen",I,.36,-.25,"x.oox.x.oox.",dict(still=True)),
 ("rassel",I,.15,.4,"x.o.o.x.o.o."),
 ("klatsch",I,.26,.1,"......x.....",dict(still=True)),
 ("zupf",I,.72,-.04,"0...0.5...7.|0...0.5.5.n.",dict(ab=31,bass=True)),
 ("bass",K,.42,0,"0...0.5...7.|0...0.5.5.n.",dict(ab=31,bass=True)),
 ("gitarre",I,.24,.35,"x...x.x...x.|x...x.x.x.x.",dict(ab=57,still=True)),
 ("banjo",I,.20,-.35,"0.1.2.3.2.1.",dict(ab=57)),
 ("akkord",I,.12,.2,"x_____x_____",dict(ab=55,teile="C")),
 ("snare",K,.50,.05,"......x....o",dict(f4="......x..o.x",f8="x.xxx.x.xxxx")),
 ("hut",K,.20,.35,"x.o.x.x.o.x."),
 ("celli",K,.26,-.25,"0.0.1.2.0.1.",dict(ab=45)),
 ("chug",K,.24,.3,"g...g.g...g.",dict(ab=40)),
 ("posaun",H,.28,.2,"x.....x...x.|x...x.x.....",dict(ab=50)),
 ("tomm",H,.34,-.2,"..x.x...x.xx"),*KR6)
S["hymne"]=st(8,
 ("kick",I,.82,0,"x.....x.x.....x.|x.....x.x..x..x.",dict(f8="x.......x...x...",still=True)),
 ("snare",I,.50,.05,"....x.......x...",dict(f4="....x.......x.xx",f8="....x.......xxxx")),
 ("snare",I,.42,.05,"................",dict(f8="hh.hh.hhmm.m....")),
 ("marsch",I,.24,.2,"xooxooxoxooxooxo",dict(still=True)),
 ("bass",I,.68,-.04,"0.0.0.0.0.0.5.5.|0.0.0.0.0.0.5.n.",dict(ab=28,bass=True)),
 ("geigen",I,.20,-.3,"0.0.1.1.2.2.1.1.",dict(ab=57)),
 ("horn",I,.20,.25,"x_______x_______",dict(ab=50,teile="BC")),
 ("klatsch",K,.32,-.1,"....x.......x..."),
 ("hut",K,.20,.35,"x.o.x.o.x.o.x.O."),
 ("pauke",K,.44,0,"0.......0.....0.|0.......2.2.2...",dict(ab=38)),
 ("kraft",K,.28,-.25,"g_______g_______|g_____g___g_____",dict(ab=40)),
 ("celli",K,.27,.25,"0.012.012.012.01",dict(ab=45)),
 ("posaun",K,.26,.2,"x.......x..x....|x..x..x.x.......",dict(ab=50)),
 ("tromp",H,.28,-.2,"x.xxx...x.......|x..x..x.x.xxx.x.",dict(ab=62)),
 ("tomt",H,.38,-.1,"x..x..x.x.x.xxxx"),*KR)
S["stamm"]=st(8,
 ("tomt",I,.46,-.15,"t..t..m.t..t.mhh|t..t..m.t.tth.m.",dict(f8="t.tt.tm.mm.hhhtt",still=True)),
 ("kick",I,.76,0,"x.....x.x.....x.",dict(still=True)),
 ("stampf",I,.46,.1,"....x.......x...",dict(still=True)),
 ("klatsch",I,.32,-.1,"....x.......x..x",dict(still=True)),
 ("conga",I,.32,.35,"x.oxo.xox.oxo.xo"),
 ("schlitz",I,.26,-.4,"..x..o.x..x..o.x"),
 ("marimba",I,.28,.3,"0..2..1.3..2.1..|0..2..3.4..3.2..",dict(ab=52)),
 ("bass",I,.66,-.04,"0..0..0.7..0..n.|0..0..0.5..7..n.",dict(ab=28,bass=True)),
 ("snare",K,.50,.05,"....x..o....x..o",dict(f4="....x..o....x.xx",f8="x..xx.xxx.xxx.xx")),
 ("hut",K,.18,.35,"x.xxx.xxx.xxx.xx"),
 ("celli",K,.28,-.25,"0.0.1.0.0.2.1.0.",dict(ab=43)),
 ("chug",K,.28,.3,"g..g..g.g..g..g.",dict(ab=40)),
 ("posaun",K,.28,.2,"x..x............|x..x..x.........",dict(ab=48)),
 ("tromp",H,.28,-.2,"x..x..x.x..x..x.|........x.x.x.x.",dict(ab=62)),
 ("djembe",H,.44,-.3,"x.xxx.xxx.xxxxxx"),*KR)
S["rock"]=st(8,
 ("kick",I,.82,0,"x..x..x.x.x..x..|x.....x.x.x...x.",dict(f8="x..x..x.x.x.x...",still=True)),
 ("snare",I,.56,.05,"....x.......x..o",dict(f4="....x.......x.xx",f8="x..x..x.x.x.xxxx",still=True)),
 ("snare",K,.40,.05,"................",dict(f8="..hh..m.mm.t....")),
 ("hut",W,.17,.35,"x.x.x.x.x.x.x.x."),
 ("hut",K,.24,.35,"O...O...O...O..."),
 ("hut",K,.18,.35,"..x...x...x...x."),
 ("bass",I,.70,-.04,"0.000.000.007.5n|0.000.000.005.8n",dict(ab=28,bass=True,still=True)),
 ("chug",W,.22,-.3,"g.ggg.ggg.ggg.g.",dict(ab=40)),
 ("chug",K,.40,-.3,"g.ggg.ggg.ggg.g.",dict(ab=40)),
 ("kraft",K,.32,.28,"g_____g_____g_g_|g_____g_____g___",dict(ab=40)),
 ("geigen",I,.17,.3,"0.2.3.2.0.2.3.2.",dict(ab=57,teile="BC")),
 ("celli",K,.22,-.2,"0120120120120123",dict(ab=45)),
 ("posaun",K,.24,.2,"x.....x.........|x.....x.....x...",dict(ab=50)),
 ("tromp",H,.29,-.2,"x.....x.....x...|x..x..x...x.x.x.",dict(ab=62)),
 ("tomm",H,.34,-.2,"..xx..x.xx.xx.xx"),*KR)
S["boss"]=st(8,
 ("kick",I,.82,0,"x.x...x.x.x...x.|x.x...x.x.x..xx.",dict(f8="x.....x.....x...",still=True)),
 ("snare",I,.54,.05,"....x..o....x.oo",dict(f4="....x..o....xxxx",f8="x.xxx.xxx.xxxxxx",still=True)),
 ("hut",I,.18,.35,"x.x.x.x.x.x.x.O."),
 ("pauke",I,.46,0,"0.....0.....0...|0.....0...2.2...",dict(ab=38)),
 ("bass",I,.68,-.04,"0.000.003.007.8n|0.000.003.005.8n",dict(ab=28,bass=True,still=True)),
 ("celli",I,.30,-.25,"0120120120120123|0120120123452010",dict(ab=45)),
 ("chug",K,.36,.3,"g.ggg.ggg.ggg.gg",dict(ab=40)),
 ("kraft",K,.28,-.28,"g_____g___g_____|g_____g_____g_g_",dict(ab=40)),
 ("geigen",K,.21,.25,"0.0.1.1.2.2.3.3.",dict(ab=57)),
 ("posaun",K,.28,.2,"x..x..x.........|x.....x...x.x...",dict(ab=48)),
 ("tuba",K,.40,0,"0.....0.....0...",dict(ab=34,bass=True)),
 ("tromp",H,.30,-.2,"x..x..x...x.x...|....x.x.x..x..x.",dict(ab=62)),
 ("tomt",H,.40,-.1,"x..x..x.xx.xx.xx"),*KR)
S["seefahrt"]=st(6,
 ("kick",I,.76,0,"x.....x.....|x.....x...x.",dict(f8="x.....x.x.x.",still=True)),
 ("stampf",I,.40,-.1,"x...........|x.....x.....",dict(teile="B")),
 ("klatsch",I,.30,.12,"......x.....|......x...x.",dict(teile="B",still=True)),
 ("rahmen",I,.34,-.25,"x...o.x...o.|x...o.x.o.o.",dict(still=True)),
 ("schellen",I,.13,.4,"..x.x...x.x."),
 ("snare",I,.30,.05,"......x...o.",dict(f4="......x.o.xx",f8="x.xxx.x.xxxx",teile="AB")),
 ("zupf",I,.72,-.04,"0.....5.....|0.....5...n.",dict(ab=31,bass=True)),
 ("bass",K,.42,0,"0...0.5...5.|0...0.5...n.",dict(ab=31,bass=True)),
 ("gitarre",I,.24,.35,"....x.....x.|....x...x.x.",dict(ab=57,still=True)),
 ("banjo",I,.18,-.35,"0.1.2.1.2.3.|0.2.1.3.2.1.",dict(ab=57,teile="AB")),
 ("marimba",W,.17,-.3,"0...1.2...1.",dict(ab=60,teile="C")),
 ("snare",K,.50,.05,"......x....o",dict(f4="......x..o.x",f8="x.xxx.x.xxxx")),
 ("hut",K,.20,.35,"x.o.x.x.o.x."),
 ("celli",K,.27,-.25,"0.0.1.2.0.1.",dict(ab=45)),
 ("posaun",K,.25,.2,"x.....x.....|x.....x...x.",dict(ab=50)),
 ("chug",K,.26,.3,"g...g.g...g.",dict(ab=40)),
 ("tromp",H,.28,-.2,"x...x.x.....|x.....x.x.x.",dict(ab=62)),
 ("tomt",H,.36,-.1,"x...x.x...x."),*KR6)
S["schwer"]=st(6,
 ("kick",I,.84,0,"x...x.....x.|x...x.x.....",dict(f8="x...x...x...",still=True)),
 ("snare",I,.54,.05,"......x.....",dict(f4="......x...xx",f8="..xx..xx..xx",still=True)),
 ("tomt",I,.42,-.2,"t.....t.h.t.|t.....t.m.tt",dict(f8="t...m...h.mt")),
 ("pauke",I,.46,0,"0.....0.....|0.....0.2.2.",dict(ab=38)),
 ("bass",I,.70,-.04,"0...0.0.7.n.|0...0.0.5.n.",dict(ab=28,bass=True,still=True)),
 ("celli",I,.29,-.25,"012012012321|012012343210",dict(ab=45)),
 ("hut",K,.20,.35,"x.x.x.x.x.x."),
 ("amboss",K,.16,.4,"x...........|x.....x....."),
 ("chug",K,.36,.3,"g.ggg.g.ggg.",dict(ab=40)),
 ("kraft",K,.30,-.28,"g_____g_____|g_____g___g_",dict(ab=40)),
 ("tuba",K,.42,0,"0.....0.....",dict(ab=34,bass=True)),
 ("posaun",K,.28,.2,"x...x.......|x...x.x.....",dict(ab=48)),
 ("tromp",H,.30,-.2,"x...x.x.....|x.....x.x.x.",dict(ab=62)),
 ("tomm",H,.36,-.1,"x..x..x..xxx"),*KR6)
S["schlitten"]=st(8,
 ("kick",I,.78,0,"x...x...x...x.x.|x...x...x..x..x.",dict(f8="x.......x.x.....",still=True)),
 ("snare",I,.50,.05,"....x.......x..o",dict(f4="....x.......x.xx",f8="x.xxx.x.x.xx....")),
 ("snare",I,.40,.05,"................",dict(f8="............hmtt")),
 ("schellen",I,.42,.3,"x.o.x.o.x.o.x.o.|x.o.x.o.x.o.x.xx",dict(still=True)),
 ("hut",K,.18,-.35,"..x...x...x...O."),
 ("bass",I,.68,-.04,"0...5.0.3...5.n.|0...5.0.8.5...n.",dict(ab=28,bass=True,still=True)),
 ("gitarre",I,.26,-.3,"..x...x...x...x.|..x...x.x.x...x.",dict(ab=57,still=True)),
 ("glockspl",W,.13,.35,"0.2.1.2.3.2.1.2.|0.2.1.2.4.3.2.1.",dict(ab=79,teile="AB")),
 ("banjo",W,.18,-.4,"0.1.2.1.0.1.2.1.",dict(ab=57,teile="B")),
 ("geigen",K,.22,.3,"0120120123210120|0120120120123454",dict(ab=60)),
 ("chug",K,.32,-.3,"g.g.g.ggg.g.g.gg",dict(ab=40)),
 ("celli",K,.24,.25,"0...0.0.0...0.0.",dict(ab=43)),
 ("posaun",K,.27,.2,"x.....x...x.....|x..x..x.........",dict(ab=50)),
 ("glockspl",K,.12,.4,"4.3.2.3.4.3.2.1.",dict(ab=79)),
 ("tromp",H,.28,-.2,"x..x..x...x.....|......x.x.x.x...",dict(ab=62)),
 ("tomt",H,.36,-.1,"x..x..x.x..x.xxx"),*KR)
L={}
def lied(n,tempo,stil,stimme,kampf,folge,teile,tonart=0,**k):
    L[n]=dict(tempo=tempo,takt=S[stil]["takt"],tonart=tonart,stil=stil,stimme=stimme,kampfstimme=kampf,folge=folge,**k,
      teile={a:dict(melodie=b[0],akkorde=b[1],**({"gegen":b[2]} if len(b)>2 else {})) for a,b in teile.items()})
for n,a in (("schlaflied",SL),("lied",LI)): L[n]={**a,"stil":"wiege","stimme":"spieluhr"}
# Das zweite Lied der Spieluhr, für die Notenblätter ab Welt 3: „Jingle Bells“ (James Pierpont, 1857, gemeinfrei)
JV="g4.2 e5.2 d5.2 c5.2 | g4.6 g4 g4 | g4.2 e5.2 d5.2 c5.2 | a4.8 |"
JR="e5.2 e5.2 e5.4 | e5.2 e5.2 e5.4 | e5.2 g5.2 c5.3 d5 | e5.8 |"
JE="f5.2 f5.2 f5.3 f5 | f5.2 e5.2 e5.2 e5 e5 | g5.2 g5.2 f5.2 d5.2 | c5.8 |"
lied("glockenlied",200,"glockenwiege","spieluhr","","1 2 3 4 5 6 5 7 5 7",{
"1":(JV,"C C C F"),"2":("a4.2 f5.2 e5.2 d5.2 | b4.8 | g5.2 g5.2 f5.2 d5.2 | e5.8 |","F G G C"),
"3":(JV,"C C C F"),"4":("a4.2 f5.2 e5.2 d5.2 | g5.2 g5.2 g5.2 g5.2 | a5.2 g5.2 f5.2 d5.2 | c5.4 g5.4 |","F G G C"),
"5":(JR,"C C C C"),"6":("f5.2 f5.2 f5.3 f5 | f5.2 e5.2 e5.2 e5 e5 | e5.2 d5.2 d5.2 e5.2 | d5.4 g5.4 |","F C G G"),
"7":(JE,"F C G C")})
lied("dorf",104,"dorf","marimba spieluhr","","A A B A C B A",laut=.62,teile=dict(
A=("e5 g5 - g5 ~ a5 g5 e5 | ~.2 c5 e5 a5.2 g5 e5 | f5 a5 - a5 ~ c6 a5 f5 | g5.2 d5 g5 ~.2 -.2 | e5 g5 - c6 ~ b5 c6 g5 | a5.2 e5 c6.2 a5 g5 e5 | f5 a5 c6 a5 ~ g5 f5 d5 | c5.2 e5 c5 ~.2 -.2 |","C Am F G C Am F C"),
B=("a5.3 c6.3 f5.2 | b5.3 d6.3 g5.2 | g5.2 b5 e6 ~ d6 b5 g5 | a5.6 -.2 | d5 f5 a5 d6 ~ c6 a5 f5 | g5 b5 d6 b5 ~ a5 g5.2 | e5 g5 c6 e6 ~ d6 c6.2 | g5.2 e5 g5 ~.2 -.2 |","F G Em Am Dm G C C"),
C=("c6.2 b5 a5.2 e5.2 - | b5.2 a5 g5.2 e5.2 - | a5.2 g5 f5.2 c5.2 - | e5.2 g5 c6 ~.2 -.2 | d6.2 c6 a5.2 f5.2 - | c6.2 b5 a5.2 e5.2 - | f5 a5 c6 f6 ~ e6 d6 c6 | b5.2 d6 g5 ~.2 -.2 |","Am Em F C Dm Am F G")))
lied("weg",138,"pop","fiedel xylo","trompl-12","A A B A C D* A+2 B+2",dict(
A=("c5 e5 g5 c6.3 b5 g5 | ~.2 d5 g5 b5.2 a5 g5 | a5.3 g5.3 e5.2 | f5.2 g5 a5.3 -.2 | c5 e5 g5 c6.3 e6 d6 | ~.2 b5 g5 b5.2 d6.2 | c6.3 a5.3 f5.2 | g5 a5 b5 d6.3 -.2 |","C G Am F C G F G"),
B=("a5.2 a5 c6.2 a5 g5 f5 | g5.2 g5 b5.2 g5 f5 d5 | e5.3 g5.3 b5.2 | a5.4 -.2 e5 g5 | a5.2 a5 c6.2 a5 c6 d6 | b5.2 b5 d6.2 b5 d6 e6 | ~.2 d6 c6 ~.2 g5.2 | c6.2 g5 e5 g5.2 -.2 |","F G Em Am F G C C"),
C=("e6.3 d6.3 c6.2 | a5.3 c6.5 | g5.3 c6.3 e6.2 | d6.5 b5 c6 d6 | f6.3 e6.3 d6.2 | c6.3 a5.3 e5.2 | f5 a5 c6 f6.3 e6 d6 | ~.4 b5.2 g5.2 |","Am F C G Dm Am F G"),
D=("g5 - g5 g5 - g5 a5 g5 | e5 - e5 e5 - e5 g5 e5 | f5 - f5 f5 - f5 a5 c6 | g5.2 a5 b5.2 d6.2 - |","C Am F G")))
lied("nacht",132,"krimi","sax xylo","posaun-12","A A B A C B A",dict(
A=("a4 c5 e5 - - a5 g5 e5 | -.2 d#5 e5 -.4 | d5 f5 a5 - - c6 b5 a5 | g#5.2 e5 b4 ~.2 -.2 | a4 c5 e5 - - a5 g5 e5 | f5 a5 c6 f5 ~ e5 d5 c5 | b4 - d5 - g#4 - b4 a4 | ~.2 - a5 - a5 -.2 |","Am Am Dm E7 Am F E7 Am"),
B=("d5 - - f5 - a5 - d6 | c6.2 a5 e5 ~.2 -.2 | d5 - - f5 - a5 - d6 | c6.3 a5.5 | a5 c6 f6 c6 ~ a5 f5 a5 | g#5 b5 e6 b5 ~ g#5 e5 g#5 | a5.3 e5.3 c5.2 | b4 - e5 - g#5.2 -.2 |","Dm Am Dm Am F E7 Am E7"),
C=("a5 - - - - e5 a5 - | b5 a5 -.6 | c6 - - - - a5 c6 - | b5 g#5 -.6 | d6 - - - - a5 d6 - | c6 a5 -.6 | b5 d6 b5 g#5 e5 g#5 b5 d6 | c6 a5 e5 c5 a4.2 -.2 |","Am Am F E7 Dm Am E7 Am",
 "-.8 | -.2 e5 g5 a5 g5 e5 - | -.8 | -.2 b4 d5 e5 d5 b4 - | -.8 | -.2 e5 g5 a5 g5 e5 - | -.8 | -.8 |")),gegenstimme="posaun-12",eile=.06)
lied("apfel",150,"ska","akkord xylo","tromp-12","A A B A C B A",dict(
A=("g5.2 e5 g5.2 c6 - g5 | a5.2 f5 a5.2 c6.2 - | b5 - b5 a5 - g5 f5 d5 | e5.2 g5 e5 ~.2 -.2 | g5.2 e5 g5.2 c6 - f6 | ~ d6 c6 a5.2 f5 a5 c6 | b5 d6 - b5 - g5 a5 b5 | c6.2 g5 c6 ~.2 -.2 |","C F G C C F G C"),
B=("a5 a5 - a5 - c6 b5 a5 | g5 g5 - g5 - b5 a5 g5 | f5 f5 - f5 - a5 g5 f5 | e5.3 g5.3 c5.2 | d5 f5 a5 d6 ~ c6 a5 f5 | g5 b5 d6 f6 ~ e6 d6 b5 | c6 - g5 - e5 g5 c6 - | b5.2 a5 b5 ~ g5 -.2 |","Am Em F C Dm G C G"),
C=("c6.3 a5.3 f5.2 | a5.3 c6.3 f6.2 | e6.3 c6.3 g5.2 | c6.6 -.2 | f6.3 d6.3 a5.2 | d6.3 b5.3 g5.2 | c6 e6 g5 c6 e5 g5 c5 e5 | g5 - b5 - d6.2 -.2 |","F F C C Dm G C G")),-5,eile=.06)
lied("karren",158,"galopp","fiedel","pikkolo tromp-12","A A B A C B A A+2",dict(
A=("c5 d5 e5 g5 ~ a5 g5 e5 | g5 e5 d5 c5 ~.2 -.2 | f5 g5 a5 c6 ~ d6 c6 a5 | g5.3 e5.3 g5.2 | c6 c6 - a5 g5 a5 c6 d6 | e6 d6 c6 a5 ~.2 c6.2 | b5 a5 g5 d5 ~ g5 a5 b5 | c6 - g5 - c6.2 -.2 |","C C F C C Am G C"),
B=("a5.2 a5 c6 ~ a5 f5 a5 | c6.2 c6 d6 ~ c6 a5 f5 | g5.2 g5 c6 ~ g5 e5 g5 | e6.2 d6 c6 ~.2 -.2 | d6.2 d6 b5 ~ g5 b5 d6 | f6.2 e6 d6 ~ b5 g5 b5 | c6 d6 e6 c6 ~ a5 g5 e5 | c5.2 e5.2 g5.2 -.2 |","F F C C G G C C"),
C=("e6.4 c6.2 a5.2 | c6.6 b5 c6 | f6.4 c6.2 a5.2 | f5.6 a5 c6 | e6.3 d6.3 c6.2 | b5.3 a5.3 g5.2 | a5 c6 f6 e6 ~ d6 c6 a5 | b5 g5 b5 d6.3 -.2 |","Am Am F F C G F G")),-5,eile=.05)
lied("schleim",112,"funk","sax marimba","tromp-12","A A B A C* B A+2 A+2",dict(
A=("c5 - eb5..5 e5..5 g5 - bb5..5 g5..5 e5 - | - c6 - bb5..5 g5..5 ~ e5..5 g5..5 c5 - | f5 - g#5..5 a5..5 c6 - eb6..5 c6..5 a5 - | - g5 - e5..5 g5..5 ~ bb5..5 g5..5 c5 - | c5 - eb5..5 e5..5 g5 - bb5..5 g5..5 e5 - | - c6 - d6..5 eb6..5 ~ c6..5 bb5..5 g5 - | a5..5 c6..5 - a5..5 c6..5 - f6 eb6 c6..5 a5..5 f5 | g5 b5 - d6..5 f6..5 ~ d6..5 b5..5 g5 - |","C7 C7 F7 C7 C7 C7 F7 G7"),
B=("e5.1.5 c5..5 a4 c5 e5.2 -.2 | f#5.1.5 d5..5 a4 d5 f#5.2 -.2 | e5.1.5 c5..5 a4 c5 e5 g5 a5 - | f#5 a5 - c6 ~.2 -.2 | a5..5 a5..5 - c6 a5 ~ f5 a5 - | b5..5 b5..5 - d6 b5 ~ g5 b5 - | c6 - bb5..5 g5..5 e5 ~ c5 e5 g5 | ~.2 -.2 c6..5 bb5..5 g5..5 e5..5 c5 - |","Am D7 Am D7 F G C7 C7"),
C=("c5 - -.2 c5..5 d#5..5 e5 - - | g5 - -.2 g5..5 a5..5 bb5 - - | c6 - bb5 - g5 - e5 - | g5 a5 b5 d6 ~.2 -.2 |","C7 C7 C7 G7")),2,eile=.07)
lied("wald",116,"wander","floete","geigenl","A A B A C B A",dict(
A=("d5 f5 a5 d5 ~ f5 a5 - | g5 e5 c5 g5 ~ e5 c5 - | d5 f5 a5 d6 ~ c6 a5 f5 | e5.3 c5.3 a4.2 | d5 f5 a5 d5 ~ f5 a5 - | g5 a5 c6 g5 ~ e5 g5 - | a5 c6 e6 c6 ~ a5 g5 e5 | d5.2 f5 d5 ~.2 -.2 |","Dm C Dm Am Dm C Am Dm"),
B=("bb5.3 a5.3 f5.2 | g5.3 e5.3 c5.2 | f5.3 a5.3 d6.2 | a5.6 -.2 | bb5.3 d6.3 f6.2 | e6.3 c6.3 g5.2 | a5 c6 f6 c6 ~ a5 c6 a5 | c#6.3 e6.3 -.2 |","Bb C Dm Dm Bb C F A7"),
C=("d5 - - d5 - - f5 - | a5 - - a5 - - f5 - | g5 - - g5 - - bb5 - | a5 - e5 - c#5.2 -.2 | d5 - - d5 - f5 a5 d6 | ~.2 a5 f5 ~.2 d5.2 | g5 bb5 d6 bb5 ~ g5 bb5 d6 | c#6 - a5 - e5.2 -.2 |","Dm Dm Gm A7 Dm Dm Gm A7")),eile=.1)
lied("fahnen",128,"marsch","pikkolo floete","trompl-12","A A B A C B A+2",dict(
A=("g5 c6 - c6 ~ b5 c6 d6 | e6 c6 - g5 ~.2 e5 g5 | a5 c6 - f6 ~ e6 d6 c6 | d6.3 b5.3 g5.2 | e6 e6 - d6 ~ c6 b5 c6 | a5 c6 - e6 ~.2 c6 a5 | b5 g5 b5 d6 ~ f6 d6 b5 | c6.2 g5 c6 ~.2 -.2 |","C C F G C Am G C"),
B=("a5.2 a5 f5 ~ a5 c6.2 | g5.2 g5 e5 ~ g5 c6.2 | b5.2 b5 g5 ~ b5 d6.2 | e6.3 c6.3 g5.2 | a5.2 a5 f5 ~ a5 c6.2 | c6 e6 g5 c6 ~ e6 c6.2 | d6 c6 a5 f#5 ~ a5 d6 c6 | b5.2 d6.2 g5.2 -.2 |","F C G C F C D7 G"),
C=("c6.3 e6.3 a5.2 | b5.3 e6.3 g5.2 | a5.3 c6.3 f5.2 | e5.2 g5 c6 ~.2 -.2 | d6.3 f6.3 a5.2 | d6.3 b5.3 g5.2 | c6 b5 c6 e6 ~ d6 c6 g5 | b5 - d6 - g5.2 -.2 |","Am Em F C Dm G C G")),-2)
lied("suche",186,"jig","fiedel floete","akkord","A A B B C C A A B B A+2 B+2",dict(
A=("a5 e5 a5 c6.2 a5 | b5 a5 g5 a5.2 e5 | g5 d5 g5 b5.2 g5 | e5 g5 b5 g5.2 e5 | a5 e5 a5 c6.2 a5 | c6 d6 e6 a5.2 c6 | b5 g5 b5 d6 b5 g5 | a5.3 a5.2 - |","Am Am G Em Am Am G Am"),
B=("c6.2 g5 e6.2 c6 | d6.2 b5 g5.2 b5 | c6.2 a5 e6 d6 c6 | a5.3 c6.3 | c6.2 g5 e6.2 c6 | d6 e6 d6 b5.2 g5 | e5 g#5 b5 d6 b5 g#5 | a5.3 -.3 |","C G Am F C G E7 Am"),
C=("a5.2 a5.2 a5.2 | b5 g5 d5 g5.3 | f5.2 a5.2 c6.2 | b5 g#5 e5 g#5.3 | a5.2 c6.2 e6.2 | d6 b5 g5 b5.3 | b5 g#5 e5 d6 b5 g#5 | a5.3 a5.2 - |","Am G F E7 Am G E7 Am")),2,eile=.05)
lied("tor",130,"hymne","horn trompl-12","geigenl","A A B A C B A+2",dict(
A=("d5.3 a5.3 g5 f5 | ~.2 d5 f5 bb5.2 a5 g5 | a5.3 f5.3 c5.2 | e5.2 f5 g5.3 -.2 | d5.3 a5.3 d6.2 | bb5.3 d6.3 f6.2 | e6.3 c6.3 g5.2 | a5.2 f5 d5 ~.2 -.2 |","Dm Bb F C Dm Bb C Dm"),
B=("f5 f5 a5 c6 ~ a5 c6.2 | g5 g5 e5 g5 ~ e5 c5.2 | bb5 bb5 g5 d5 ~ g5 bb5.2 | a5.3 f5.3 d5.2 | c6 c6 a5 f6 ~ e6 c6.2 | e6 d6 c6 g5 ~ c6 e6.2 | d6 bb5 g5 d6 ~ bb5 g5 bb5 | a5.2 c#6.2 e6.2 -.2 |","F C Gm Dm F C Gm A7"),
C=("f6.4 d6.3 bb5 | e6.4 c6.3 g5 | f6.3 e6.3 d6.2 | a5.6 -.2 | d6.4 f6.3 d6 | e6.4 g5.3 c6 | c#6.3 a5.3 e5.2 | a5 b5 c#6 e6.3 -.2 |","Bb C Dm Dm Bb C A7 A7")))
lied("riese",120,"stamm","floete marimba","posaun-12 geigenl","A A B A C* C B A",dict(
A=("a4 a4 c5 a4 ~ d5 e5 - | d5 c5 a4 g4 ~ a4 - - | a4 a4 c5 d5 ~ e5 g5 - | a5 g5 e5 d5 ~ e5.2 - | f5 a5 - c6 ~ a5 f5 - | g5 b5 - d6 ~ b5 g5 - | a5.2 e5 g5 ~ e5 d5 c5 | a4.2 c5 a4 ~.2 -.2 |","Am Am Am Am F G Am Am"),
B=("d5.3 f5.3 a5.2 | c6.3 a5.3 e5.2 | d6.3 a5.3 f5.2 | e5.6 -.2 | f5.3 a5.3 c6.2 | b5.3 d6.3 g5.2 | g#5 b5 e6 b5 ~ g#5 b5.2 | e5 - e5 - e5.2 -.2 |","Dm Am Dm Am F G E7 E7"),
C=("a5 - a5 g5 - e5 - - | a5 - a5 g5 - e5 - - | c6 - c6 a5 - g5 - - | e5 g5 a5 - - e5 a5 - |","Am Am F Am")),-2,eile=.12)
lied("schnee",144,"schlitten","glockspl floete","trompl-12 fiedel","A A B A C* B A+2 B+2",dict(
A=("g5 - e5 g5 c6.2 g5 - | a5 - c6 a5 e5.2 - - | f5 a5 c6 a5 ~ f5 a5 c6 | b5.2 d6 g5 ~.2 -.2 | c5 e5 g5 c6 ~ b5 c6 d6 | e6.2 b5 g5.2 e5 g5 - | a5 c6 f6 e6 ~ d6 b5 d6 | c6.2 g5 c6 ~.2 -.2 |","C Am F G C Em F C"),
B=("a5.3 c6.3 f6.2 | d6.3 b5.3 g5.2 | e5 g5 b5 e6 ~ d6 b5 g5 | a5.4 -.2 c6 d6 | f6 f6 - d6 ~ a5 f5.2 | g5 b5 - d6 ~ f6 d6 b5 | c6 g5 e5 g5 c6 e6 g6 e6 | d6.2 b5 g5 ~.2 -.2 |","F G Em Am Dm G C G"),
C=("e6 - c6 - a5 - c6 - | f6 - c6 - a5 - c6 - | e6 - c6 - g5 - c6 - | d6 b5 g5 b5 d6.2 -.2 | a5 c6 e6 a6.3 g6 e6 | f6 c6 a5 f5.3 a5 c6 | d6 - f6 - d6 a5 f5 a5 | b5 d6 g6 d6 ~ b5 g5.2 |","Am F C G Am F Dm G")),-3,eile=.06)
lied("burg",136,"uhrwerk","horn xylo","tromp-12 geigenl","A A B A C B A+2",dict(
A=("d5 - f5 a5 - f5 d5 - | g5 - bb5 d6 - bb5 g5 - | a5 - c#6 e6 ~ c#6 a5 g5 | f5.2 a5 d5 ~.2 -.2 | d5 - f5 a5 - d6 a5 - | bb5 - d6 f6 - d6 bb5 - | e6 c#6 a5 g5 ~ e5 g5 a5 | d5.2 a5 d6 ~.2 -.2 |","Dm Gm A7 Dm Dm Bb A7 Dm"),
B=("a5.3 c6.3 f6.2 | e6.3 c6.3 g5.2 | bb5.3 d6.3 g5.2 | a5.6 -.2 | d6.3 f6.3 bb5.2 | c6.3 a5.3 f5.2 | g5 bb5 d6 bb5 ~ g5 bb5 d6 | c#6.2 e6 a5 ~.2 -.2 |","F C Gm Dm Bb F Gm A7"),
C=("d6 d6 d6 - a5 - f5 - | c6 c6 c6 - g5 - e5 - | bb5 bb5 bb5 - f5 - d5 - | a5 c#6 e6 c#6 a5.2 -.2 | f6.2 d6 a5 ~ d6 f6 d6 | e6.2 c6 g5 ~ c6 e6 c6 | d6.2 bb5 f5 ~ bb5 d6 f6 | e6 - c#6 - a5.2 -.2 |","Dm C Bb A7 Dm C Bb A7")),eile=.07)
lied("arena",146,"rock","trompl-12 geigenl","fiedel","A A B A C B A+2 B+2",dict(
A=("a5 a5 - a5 ~ c6 a5 g5 | f5 a5 - c6 ~ a5 f5 a5 | g5 g5 - c6 ~ e6 d6 c6 | d6.2 b5 g5 ~.2 -.2 | a5 a5 - a5 ~ c6 d6 e6 | f6 e6 - c6 ~ a5 c6 a5 | b5 b5 - d6 ~ b5 g5 b5 | g#5.2 b5 e6 ~.2 -.2 |","Am F C G Am F G E7"),
B=("c6.3 a5.3 f5.2 | d6.3 b5.3 g5.2 | e6.3 d6.3 c6.2 | a5.4 -.2 e5 g5 | a5 c6 f6 c6 ~ a5 c6.2 | b5 d6 g5 d6 ~ b5 d6.2 | e6 d6 c6 g5 ~ c6 e6.2 | d6.2 b5.2 g#5.2 -.2 |","F G Am Am F G C E7"),
C=("d6 a5 f5 a5 d6 a5 f5 a5 | c6 a5 e5 a5 c6 a5 e5 a5 | b5 g#5 e5 g#5 b5 g#5 d6 b5 | c6 b5 a5 e5 ~.2 -.2 | f6 d6 a5 d6 f6 d6 a5 d6 | e6 c6 a5 c6 e6 c6 a5 c6 | d6 b5 g#5 b5 d6 b5 e6 d6 | c6 - a5 - a5.2 -.2 |","Dm Am E7 Am Dm Am E7 Am")),-3,eile=.07)
lied("boss",166,"boss","tromp-12 geigen","trompl-12","A A B A C B A+2 B+2",dict(
A=("a4 a4 e5 a4 f5 a4 e5 d5 | c5 d5 e5 c5 a4.2 -.2 | a4 a4 e5 a4 g5 a4 f5 e5 | d5 b4 g#4 b4 ~.2 -.2 | a5 a5 e6 a5 f6 a5 e6 d6 | c6 d6 e6 c6 a5.2 -.2 | f5 a5 d6 f6 ~ e6 d6 a5 | b5 g#5 e5 b4 ~.2 -.2 |","Am Am Am E7 Am Am Dm E7"),
B=("c6.3 a5.3 f5.2 | d6.3 b5.3 g5.2 | e6.3 c6.3 a5.2 | g5.2 c6 e6 ~.2 -.2 | f6.3 c6.3 a5.2 | d6.3 g5.3 b5.2 | g#5 b5 d6 e6 ~ d6 b5 g#5 | e5 e5 - e5 - g#5 b5 - |","F G Am C F G E7 E7"),
C=("a5.6 b5 c6 | c6.6 a5.2 | d6.6 c6 a5 | b5.4 g#5.4 | a5.6 b5 c6 | f6.6 e6 d6 | d6.3 f6.3 a5.2 | g#5.3 b5.3 e6.2 |","Am F Dm E7 Am F Dm E7")),eile=.04)
lied("bosskoenig",148,"ska","akkord sax-12","posaun-12","A A B A C* A+1 B+1 A+1",dict(
A=("a5.2 e5 a5.2 c6 b5 a5 | d6.2 a5 d6.2 f6 e6 d6 | e6 - b5 - g#5 b5 d6 b5 | c6.2 a5 e5 ~.2 -.2 | a5.2 e5 a5.2 c6 b5 a5 | d6.2 a5 f5.2 a5 d6 f6 | e6 d6 b5 g#5 ~ e5 g#5 b5 | a5 - e5 - a4.2 -.2 |","Am Dm E7 Am Am Dm E7 Am"),
B=("e6 e6 - c6 ~ g5 c6.2 | d6 d6 - b5 ~ g5 b5.2 | f5 a5 - d6 ~ a5 f5.2 | e5.2 a5 c6 ~.2 -.2 | f6 f6 - c6 ~ a5 c6.2 | e6 e6 - c6 ~ g5 c6.2 | b5 g#5 b5 d6 ~ b5 g#5 e5 | e6 - e6 - e6.2 -.2 |","C G Dm Am F C E7 E7"),
C=("a4 - - c5 - - e5 - | d5 - - f5 - - a5 - | e5 - - g#5 - - b5 - | a5 g5 f5 e5 d5 c5 b4 g#4 |","Am Dm E7 Am")),-2,eile=.05)
lied("bossriese",164,"schwer","horn posaun-12","trompl-12","A A B A C B A+1 C+1 B+1",dict(
A=("d5.2 d5 f5.2 a5 | g5.2 f5 d5.3 | d5.2 d5 f5.2 bb5 | a5.3 e5.3 | d5.2 d5 f5.2 a5 | c6.2 g5 e6.3 | d6.2 bb5 f5.2 d5 | e5.3 c#5.3 |","Dm Dm Bb A7 Dm C Bb A7"),
B=("bb5.4 d6.2 | a5.4 f5.2 | g5.2 a5 c#6.2 e6 | d6.3 a5.3 | bb5.4 d6.2 | c6.2 e6 g5.3 | a5.2 c6 f6.2 c6 | c#6.3 e6.3 |","Gm Dm A7 Dm Gm C F A7"),
C=("d6 a5 d5 d6 a5 d5 | c6 a5 d5 bb5 a5 d5 | bb5 g5 d5 bb5 g5 d5 | a5 g5 d5 g5.3 | f6 d6 bb5 f6 d6 bb5 | e6 c6 g5 e6 c6 g5 | e6 c#6 a5 g5 a5 c#6 | e6.2 c#6 a5.3 |","Dm Dm Gm Gm Bb C A7 A7")),eile=.08)
lied("bossyeti",156,"stamm","tuba posaun-12","horn","A A B A C B A+2 C+2 B+2",dict(
A=("a4.2 a4 c5 ~ a4 e5 - | d5.2 c5 a4 ~ g4 a4 - | a4.2 a4 c5 ~ e5 g5 - | f5 e5 c5 d5 ~ e5.2 - | f5.2 f5 a5 ~ f5 c6 - | b5.2 g5 d5 ~ g5 b5 - | c6 b5 a5 e5 ~ g5 e5 c5 | a4.2 e5 a4 ~.2 -.2 |","Am Am Am Am F G Am Am"),
B=("c6.3 g5.3 e5.2 | b5.3 g5.3 d5.2 | a5.3 c6.3 f5.2 | e5.2 g5 c6 ~.2 -.2 | d6.3 a5.3 f5.2 | c6.3 a5.3 e5.2 | b5 g#5 e5 g#5 b5 d6 b5 g#5 | e5 - e5 - e5.2 -.2 |","C G F C Dm Am E7 E7"),
C=("a4 - e5 - a4 - e5 - | a4 a4 e5 - d5 c5 a4 - | f4 - c5 - f4 - c5 - | g4 g4 d5 - c5 b4 g4 - |","Am Am F G")),-1,eile=.08)
lied("turnier",150,"galopp","trompl-12 xylo","pikkolo tromp-12","A A B A C B A A+2",dict(
A=("g5 c6 - g5 e5 g5 c6.2 | e6 c6 - g5 ~ e5 g5 - | f5 a5 - c6 ~ a5 f5 a5 | g5.2 b5 d6 ~.2 -.2 | g5 c6 - g5 e5 g5 c6.2 | e6 e6 - d6 ~ c6 a5 - | f5 a5 c6 f6 ~ d6 b5 g5 | c6.2 e6 c6 ~.2 -.2 |","C C F G C Am F C"),
B=("a5 a5 c6 a5 ~ f5 a5.2 | b5 b5 d6 b5 ~ g5 b5.2 | c6 c6 e6 c6 ~ b5 a5 e5 | a5.3 c6.3 -.2 | f6 f6 - d6 ~ a5 d6.2 | e6 e6 - c6 ~ g5 c6.2 | d6 c6 b5 a5 g5 b5 d6 f6 | e6.2 c6.2 g5.2 -.2 |","F G Am F Dm C G C"),
C=("a5 e5 a5 c6 a5 c6 e6.2 | d6.3 b5.3 g5.2 | c6 a5 f5 a5 c6 a5 f6.2 | e6.3 c6.3 g5.2 | a5 e5 a5 c6 a5 c6 e6.2 | f6.3 d6.3 a5.2 | b5 d6 g5 b5 d6 f6 d6 b5 | g5 - b5 - d6.2 -.2 |","Am G F C Am Dm G G")),-2,eile=.05)
lied("jux",168,"kirmes","akkord xylo","pikkolo akkord","A A B A C C B A A+2",dict(
A=("c6..5 d6..5 e6 g5 e6 ~ c6 g5.2 | d6..5 e6..5 f6 a5 f6 ~ d6 a5.2 | g5 b5 d6 b5 g5 a5 b5 g5 | c6 e6 c6 g5 ~.2 -.2 | c6..5 d6..5 e6 g5 e6 ~ g6 e6.2 | d6..5 e6..5 f6 a5 f6 ~ d6 a5.2 | b5 d6 g5 b5 a5 b5 c6 d6 | c6.2 g5.2 c6.2 -.2 |","C Dm G C C Dm G C"),
B=("a5 a5 - a5 c6 b5 a5.2 | g5 g5 - g5 b5 a5 g5.2 | f5 f5 - a5 c6 a5 f5.2 | g5.3 b5.3 d6.2 | e6 e6 - e6 c6 d6 e6.2 | f6 f6 - f6 d6 e6 f6.2 | g6 d6 b5 g5 f6 d6 b5 g5 | c6 - g5 - c6.2 -.2 |","Am G F G C Dm G C"),
C=("g5 f#5 g5 - e6 d#6 e6 - | c6 b5 c6 - g5 f#5 g5 - | a5 g#5 a5 - f6 e6 f6 - | d6 c#6 d6 - b5.2 g5.2 |","C C F G")),0,eile=.03)
lied("bossritter",160,"boss","xylo posaun-12","trompl-12","A A B A C B A+2 B+2",dict(
A=("d5 f5 a5 d5 f5 a5 d6 a5 | bb5 a5 g5 f5 ~ d5 -.2 | g5 bb5 d6 g5 bb5 d6 g6 d6 | c#6 a5 e5 g5 ~.2 -.2 | d6 a5 f5 d6 a5 f5 d5 f5 | bb5 d6 f6 d6 ~ bb5 f5.2 | e5 a5 c#6 e6 ~ c#6 a5 g5 | f5 - d5 - d6.2 -.2 |","Dm Bb Gm A7 Dm Bb A7 Dm"),
B=("f6.3 c6.3 a5.2 | e6.3 c6.3 g5.2 | d6.3 bb5.3 g5.2 | a5.2 d6 f6 ~.2 -.2 | bb5 bb5 - d6 ~ f6 d6.2 | c6 c6 - e6 ~ g6 e6.2 | c#6 e6 g6 e6 c#6 a5 g5 e5 | a5 a5 - a5 - c#6 e6 - |","F C Gm Dm Bb C A7 A7"),
C=("d5 - f5 - a5 - f5 - | d5 d5 f5 - a5 f5 d5 - | e5 - g5 - c#6 - a5 - | a5 a5 c#6 - e6 c#6 a5 - | bb5 - d6 - f6 - d6 - | g5 g5 bb5 - d6 bb5 g5 - | a5 c#6 e6 c#6 a5 g5 e5 c#5 | d5 - a5 - d6.2 -.2 |","Dm Dm A7 A7 Bb Gm A7 Dm")),eile=.06)
lied("strand",172,"seefahrt","akkord floete","fiedel trompl-12","A A B B A C B A+2 B+2",dict(
A=("g5.2 e5 c6.2 g5 | e6.2 d6 c6.2 g5 | a5.2 g5 f5.2 a5 | g5.3 d5.2 - | g5.2 e5 c6.2 g5 | e6.2 d6 c6.2 a5 | b5 c6 b5 g5 a5 b5 | c6.3 c6.2 - |","C C F G C Am G C"),
B=("c6.2 c6 a5.2 f5 | g5.2 a5 g5.2 - | d6.2 d6 b5.2 g5 | e6.3 c6.2 - | f6.2 e6 c6.2 a5 | e6.2 c6 g5.2 g5 | d6 e6 d6 b5 a5 g5 | c6.2 e6 c6.2 - |","F C G C F C G C"),
C=("a5.3 c6.2 b5 | g5.3 b5.3 | a5.2 c6 f6.2 e6 | e6.3 g5.2 - | f6.2 e6 d6.2 a5 | c6.2 b5 a5.2 e5 | d5 f5 a5 d6 c6 a5 | b5.3 d6.2 - |","Am Em F C Dm Am Dm G")),eile=.05)
lied("glut",160,"vulkan","xylo akkord-12","trompl-12 geigen","A A B A C B A+2 B+2",dict(
A=("a5.2 a5 c6 ~ b5 a5 e5 | a5.2 a5 d6 ~ f6 d6 a5 | f5 a5 c6 f6 ~ e6 c6 a5 | b5.2 g#5 e5 ~.2 -.2 | a5.2 a5 c6 ~ e6 d6 c6 | d6.2 b5 g5 ~ b5 d6 b5 | c6 a5 f5 a5 ~ c6 f6 c6 | b5 d6 e6 g#5 ~.2 -.2 |","Am Dm F E7 Am G F E7"),
B=("e6.3 c6.3 a5.2 | d6.3 b5.3 g5.2 | c6.3 a5.3 f5.2 | b5.2 e6 g#5 ~.2 -.2 | a5 c6 e6 a5 ~ c6 e6.2 | b5 d6 g5 b5 ~ d6 b5.2 | a5 c6 f6 c6 ~ a5 c6.2 | e6 d6 b5 g#5 e5.2 -.2 |","Am G F E7 Am G F E7"),
C=("c6 g5 c6 e6 ~ d6 c6.2 | b5 g5 b5 d6 ~ c6 b5.2 | a5 f5 a5 d6 ~ c6 a5.2 | c6 a5 e5 a5 ~.2 -.2 | f6.2 c6 a5 ~ c6 f6 c6 | e6.2 c6 g5 ~ c6 e6 c6 | d6.2 a5 f5 ~ a5 d6 f6 | e6 d6 b5 g#5 ~ b5 e6.2 |","C G Dm Am F C Dm E7")),eile=.07)
lied("wueste",150,"karawane","floete akkord-12","trompl-12 fiedel","A A B A C B A+2 B+2",dict(
A=("d6.2 c6 bb5 ~ a5 f#5 a5 | a5.2 bb5 a5 ~ g5 f#5 d5 | eb5 g5 bb5 g5 ~ eb5 g5 bb5 | a5.2 f#5 d5 ~.2 -.2 | g5.2 bb5 d6 ~ c6 bb5 g5 | c6.2 eb6 c6 ~ bb5 g5 eb5 | g5 bb5 eb6 bb5 ~ g5 bb5 eb6 | d6 c6 a5 f#5 d5.2 -.2 |","D D Eb D Gm Cm Eb D"),
B=("d6.3 bb5.3 g5.2 | eb6.3 c6.3 g5.2 | g6.3 eb6.3 bb5.2 | a5.2 d6 f#6 ~.2 -.2 | g6 d6 bb5 g5 ~ bb5 d6.2 | eb6 c6 g5 c6 ~ eb6 c6.2 | bb5 eb6 g6 eb6 bb5 g5 bb5 eb6 | d6 c6 a5 f#5 d5.2 -.2 |","Gm Cm Eb D Gm Cm Eb D"),
C=("d5 d5 - f#5 ~ a5 d6.2 | d6 c6 a5 bb5 ~ a5 f#5.2 | eb5 eb5 - g5 ~ bb5 eb6.2 | d6 a5 f#5 a5 ~ f#5 d5.2 | c6 c6 - eb6 ~ g6 eb6.2 | d6 d6 - bb5 ~ g5 bb5.2 | g5 bb5 eb6 g6 ~ eb6 bb5 g5 | a5 f#5 d5 f#5 a5.2 d6.2 |","D D Eb D Cm Gm Eb D")),eile=.06)
# Funkelhöhle: ein Klang wird gerufen, und der Berg antwortet
lied("hoehle",148,"grotte","glockspl floete-12","trompl-12 xylo","A A B A C B A+2 B+2",dict(
A=("e5 g5 b5 e6 ~ b5 g5 - | -.2 b5 e6 - g5 b5 - | d5 g5 b5 d6 ~ b5 g5 - | -.2 a5 d6 - f#5 a5 - | c6.2 g5 e5 ~ g5 c6 e6 | d6.2 a5 f#5 ~ a5 d6 f#6 | g6 e6 b5 g5 ~ e5 g5 b5 | a5 f#5 d#5 b4 ~.2 -.2 |","Em Em G D C D Em B7"),
B=("e6.3 c6.3 g5.2 | f#6.3 d6.3 a5.2 | g6.3 d6.3 b5.2 | e6 b5 g5 b5 ~.2 -.2 | c6.2 e6 c6 ~ a5 e5 a5 | d6.2 f#6 d6 ~ a5 f#5 a5 | e6 c6 g5 e5 g5 c6 e6 g6 | f#6 d#6 b5 a5 f#5.2 -.2 |","C D G Em Am D C B7"),
C=("e5 e5 - g5 ~ b5 e5.2 | c#6 a5 e5 a5 ~ c#6 a5.2 | g5 g5 - b5 ~ e6 b5.2 | c#6 e6 c#6 a5 ~ e5 a5.2 | g5 c6 e6 c6 ~ g5 e5.2 | d6 b5 g5 b5 ~ d6 g6.2 | a5 c6 e6 a5 ~ c6 e6.2 | d#6 b5 a5 f#5 b5.2 -.2 |","Em A Em A C G Am B7")),eile=.06)
# Wolken: weite Sprünge nach oben, und jeder Schluss bleibt in der Luft hängen
lied("wolken",158,"himmel","geigenl floete","trompl-12 xylo","A A B A C B A+2 B+2",dict(
A=("d5 f#5 a5 d6.3 a5.2 | c#6.3 a5.3 e5.2 | b4 d5 f#5 b5.3 f#5.2 | b5.2 a5 g5 ~.2 -.2 | d5 f#5 a5 d6.3 f#6.2 | e6.3 c#6.3 a5.2 | b5 d6 g5 b5 ~ a5 g5 b5 | a5.3 c#6 e6.2 -.2 |","D A Bm G D A G A"),
B=("g6.3 d6.3 b5.2 | e6.3 c#6.3 a5.2 | f#5 a5 c#6 f#6.3 c#6.2 | d6.4 b5.2 -.2 | b5 d6 g6 d6 ~ b5 g5 b5 | a5 d6 f#6 d6 ~ a5.2 f#5 | e5 g5 b5 e6.3 g5.2 | e6 c#6 a5 e5 a5.2 -.2 |","G A F#m Bm G D Em A"),
C=("c6.2 e6 g6 ~ e6 c6.2 | b5.2 d6 g6 ~ d6 b5.2 | a5 d6 f#6 a5 d6 f#6 d6 a5 | f#6.4 a5.2 -.2 | e6.2 c6 g5 ~ c6 e6.2 | d6.2 b5 g5 ~ b5 d6.2 | c#6 e6 a5 c#6 e6 c#6 a5 e5 | a5.4 e6.2 -.2 |","C G D D C G A A")),eile=.06)
# Donnerorchester: ein strenger Marsch in Moll, der sich bei jedem Refrain selbst zum Lachen bringt
lied("donner",120,"gewitter","geigenl horn-12","trompl-12 xylo","A A B A C B A+2 B+2",dict(
A=("e5 - g5 - b5 ~ e6 - | d6 - b5 - g5.2 -.2 | c6 - a5 - e5 ~ a5 - | b5 - f#5 - d#5.2 -.2 | e5 g5 b5 g5 e6 ~ b5 - | d6 b5 g5 b5 d6 ~ g6 - | c6 e6 a5 c6 f#5 ~ a5 - | b5 a5 f#5 d#5 b4.2 -.2 |","Em G Am B7 Em G Am B7"),
B=("g5.3 b5.3 d6.2 | c6.3 b5.3 a5.2 | a5.3 d6.3 f#6.2 | g6.4 d6.2 -.2 | e6.3 c6.3 g5.2 | d6.3 b5.3 g5.2 | c6 b5 a5 g5 f#5 a5 c6 e6 | d#6.3 b5.3 f#5.2 |","G Am D G C G Am B7"),
C=("e5 e5 e5 - b5 b5 b5 - | a5 a5 a5 - e6.2 -.2 | d5 d5 d5 - a5 a5 a5 - | g5 g5 g5 - d6.2 -.2 | c6 b5 a5 g5 f#5 ~ a5 c6 | b5 a5 g5 f#5 e5 ~ g5 b5 | a5 c6 e6 c6 a5 ~ e5 a5 | b5 d#6 f#6 b5 ~.2 -.2 |","Em Am D G Am Em Am B7")),eile=.06)
# Hagelburg: Graf Graupel lässt bitten, und selbst die Belagerung verbeugt sich am Ende jeder Zeile
lied("hagel",132,"belagerung","floete horn-12","trompl-12 xylo","A A B A C B A+2 B+2",dict(
A=("c5.2 f5.2 a5 ~ c6.2 | d6 c6 a5 f5 c5.2 -.2 | bb5.2 d6 bb5 g5 ~ bb5.2 | a5 g5 e5 g5 c5.2 -.2 | c5.2 f5.2 a5 ~ c6.2 | f6 e6 d6 c6 d6 ~ a5 - | bb5 d6 g6 d6 bb5 g5 bb5 d6 | c6 bb5 g5 e5 c5.2 -.2 |","F F Bb C F Dm Gm C"),
B=("f6.3 c6.3 a5.2 | g6.3 e6.3 c6.2 | d6.3 a5.3 f5.2 | bb5.2 d6 f6 ~.2 -.2 | f6.2 c6 a5 c6 ~ f6.2 | e6.2 c6 g5 c6 ~ e6.2 | d6 bb5 g5 bb5 d6 g6 f6 d6 | c6 e6 g6 e6 c6.2 -.2 |","F C Dm Bb F C Gm C"),
C=("a5 - a5 - f5 ~ d5 - | a5 - c#6 - e6.2 -.2 | d6 - d6 - a5 ~ f5 - | e5 - a5 - c#6.2 -.2 | bb5.2 d6 bb5 g5 ~ d5.2 | c6.2 e6 c6 g5 ~ e5.2 | a5 c6 f6 c6 a5 f5 a5 c6 | bb5 g5 e5 g5 c6.2 -.2 |","Dm A Dm A Gm C F C")),eile=.06)
# Vogelzug: ein Walzer, bei dem sich Flöte und Geige vorn abwechseln
lied("vogelzug",178,"schwinge","floete geigenl","trompl-12 fiedel","A A B A C B A+2 B+2",dict(
A=("g5.2 b5 d6.2 b5 | c6.2 e6 g5.2 e5 | d5.2 f#5 a5.2 d6 | b5.3 d6.2 - | g5.2 b5 e6.2 b5 | c6.2 a5 e6.2 c6 | a5 d6 f#6 d6 a5 f#5 | g5.3 d6.2 - |","G C D G Em Am D G"),
B=("e6.2 c6 g5.2 c6 | d6.2 b5 g5.2 b5 | c6.2 a5 e5.2 a5 | b5.3 f#5.2 - | e6.2 g6 e6.2 c6 | d6.2 g6 d6.2 b5 | a5 c6 e6 a5 c6 e6 | d6.3 a5.2 - |","C G Am Bm C G Am D"),
C=("e5.2 g5 b5.2 e6 | d6.2 b5 g5.2 d5 | c6.2 e6 c6.2 a5 | b5.3 d#6.2 - | e6.2 b5 g5.2 b5 | c6.2 g5 e5.2 g5 | a5 c6 e6 c6 a5 e5 | f#5 a5 d6.2 d6.2 |","Em G Am B7 Em C Am D")),eile=.06)
# Das Auge des Sturms: außen wirbelt es, und im Refrain ist es plötzlich still wie ein Schlaflied
lied("auge",164,"strudel","fiedel glockspl","trompl-12 geigen","A A B A C B* A+2 B+2",dict(
A=("d5 a5 f5 a5 d6 a5 f5 a5 | c6 a5 f5 a5 c6.2 -.2 | bb5 g5 d5 g5 bb5 d6 bb5 g5 | a5 e5 c#5 e5 a5.2 -.2 | d6 a5 f5 a5 d6 f6 d6 a5 | c6 g5 e5 g5 c6 e6 c6 g5 | bb5 d6 f6 d6 bb5 f5 bb5 d6 | c#6 a5 e5 g5 a5.2 -.2 |","Dm F Gm A7 Dm C Bb A7"),
B=("a5.3 c6.3 f6.2 | e6.3 c6.3 g5.2 | d6.3 a5.3 f5.2 | bb5.4 d6.2 -.2 | a5.3 c6.3 f6.2 | g6.3 e6.3 c6.2 | bb5 d6 g6 d6 ~ bb5 d6.2 | c#6.3 e6.3 a5.2 |","F C Dm Bb F C Gm A7"),
C=("f5 f5 - a5 ~ d6 a5.2 | e5 e5 - g5 ~ c6 g5.2 | d5 d5 - f5 ~ bb5 f5.2 | c#5 e5 a5 c#6 ~.2 -.2 | f6 d6 a5 f5 ~ a5 d6.2 | e6 c6 g5 e5 ~ g5 c6.2 | d6 bb5 g5 d5 ~ g5 bb5.2 | a5 c#6 e6 g6 e6.2 -.2 |","Dm C Bb A Dm C Gm A7")),eile=.06)
# Nimbus: Jede Zeile fängt mit einem Hicks an, eine Oktave nach oben. Und der Refrain ist das Lied der Spieluhr aus Lichtental, ganz groß
lied("nimbus",152,"wal","horn geigenl","trompl-12 geigen","A A B A C B A+2 B+2 B+2",dict(
A=("a4 a5 - e5 ~ a5 c6.2 | e6.3 c6.3 a5.2 | f4 f5 - c5 ~ f5 a5.2 | d6.3 b5.3 g5.2 | a4 a5 - e5 ~ a5 c6.2 | g6.3 e6.3 c6.2 | f6 c6 a5 f5 ~ a5 c6.2 | b5.2 g#5.2 e5.2 -.2 |","Am Am F G Am C F E"),
B=("c5.2 e5.2 g5.4 | c6.6 g5.2 | a5.2 f5.2 a5.4 | g5.6 -.2 | c5.2 e5.2 g5.4 | c6.4 e6.4 | d6.2 c6.2 a5.4 | c6.6 -.2 |","C C F C C C F C"),
C=("d6.2 a5 f5 ~ a5 d6.2 | c6.2 a5 e5 ~ a5 c6.2 | b5.2 g#5 e5 ~ g#5 b5.2 | c6 a5 e5 a5 c6.2 -.2 | f6.2 d6 a5 ~ d6 f6.2 | e6.2 c6 a5 ~ c6 e6.2 | a5 c6 f6 c6 a5 f5 a5 c6 | b5 g#5 e5 b4 e5.2 -.2 |","Dm Am E Am Dm Am F E")),eile=.06)
DR={"kick","snare","hut","hutauf","ride","crash","tomh","tomm","tomt","klatsch","stampf","rand","marsch","conga","djembe","bongo","glocke","rassel","klave","guiro","schlitz","rahmen","amboss","schellen"}
for v in S.values():
    for q in v["spuren"]:
        if v in (S["wiege"],S["glockenwiege"]): continue
        n,l=q[0],q[1]
        k=.8 if n=="kick" else 1.4 if n in("hut","rassel","ride") else 1.1 if n in DR else 1.0 if n in("bass","zupf","funk","tuba") else {I:1.75,W:2.0,K:1.15,H:1.2,X:1}[l]
        if n=="pauke": k=1.1
        if n=="celli" and l==I: k=1.3
        if v is S["dorf"] and k==1.75: k=2.6
        if v is S["krimi"] and n in("gitarre","xylo"): k=3
        q[2]=round(q[2]*k,2)
Z=dict(dorf=1.0,weg=.93,nacht=1.12,apfel=.98,karren=.85,schleim=1.0,wald=1.02,fahnen=1.05,suche=.78,tor=.87,riese=.88,schnee=.95,burg=.95,arena=.87,boss=.84,bosskoenig=1.02,bossriese=.88,bossyeti=.95,turnier=.85,jux=.9,bossritter=.88,strand=.92,glut=.92,wueste=.92,hoehle=.95,wolken=.92,donner=.9,hagel=.9,vogelzug=.92,auge=.9,nimbus=.9,lied=.62,glockenlied=.62,schlaflied=.8)
for n,v in L.items(): v["pegel"]=Z[n]
for n in ("wander","pop"):
    for q in S[n]["spuren"]:
        if q[1]==H: q[2]=round(q[2]*1.3,2)
for n in ("funk","ska"):
    for q in S[n]["spuren"]:
        if q[1]==K: q[2]=round(q[2]*1.3,2)
# Was hier nicht steht, etwa still und orchester aus dem Finale, bleibt so, wie es in der Datei ist
S={**{n:v for n,v in alt["stile"].items() if n not in S},**S}
L={**{n:v for n,v in alt.items() if n not in L and n not in("_hinweis","stile")},**L}
# --- schreiben
J=lambda x:json.dumps(x,ensure_ascii=False)
o='{\n  "_hinweis": '+J(alt["_hinweis"])+',\n  "stile": {\n'
o+=',\n'.join(f'    {J(n)}: {{'+', '.join(f'{J(k)}: {J(x)}' for k,x in v.items() if k!="spuren")+', "spuren": [\n'+',\n'.join('      '+J(q) for q in v["spuren"])+'\n    ]}' for n,v in S.items())+'\n  },\n'
its=list(L.items())
for i,(n,v) in enumerate(its):
    o+=f'  {J(n)}: {{\n    '+', '.join(f'{J(k)}: {J(x)}' for k,x in v.items() if k!="teile")+',\n    "teile": {\n'
    o+=',\n'.join(f'      {J(k)}: {{\n'+',\n'.join(f'        {J(a)}: {J(b)}' for a,b in t.items())+'\n      }' for k,t in v["teile"].items())
    o+='\n    }\n  }'+(',' if i<len(its)-1 else '')+'\n'
N={'c':0,'d':2,'e':4,'f':5,'g':7,'a':9,'b':11}
pc=lambda s:(N[s[0].lower()]+(1 if '#' in s else -1 if len(s)>1 and s[1]=='b' else 0))%12
fehler=0
for n,v in L.items():
    for k,t in v["teile"].items():
        for feld in ("melodie","gegen"):
            if feld not in t: continue
            bars=[b.split() for b in t[feld].split('|')[:-1]]; ch=t["akkorde"].split()
            if len(bars)!=len(ch): print(n,k,feld,"Takte",len(bars),len(ch)); fehler+=1; continue
            for b,(bar,c) in enumerate(zip(bars,ch)):
                r=pc(c); m='m' in c; tones={r,(r+(3 if m else 4))%12,(r+7)%12}|({(r+10)%12} if '7' in c else set()); p=0
                for w in bar:
                    no,_,l=w.partition('.'); l=float(l or 1)
                    if no not in '-~' and (p%(4 if v["takt"]==8 else 3)==0 or l>=2) and pc(no[:-1]) not in tones: print(f'  {n} {k}{b+1}: {no} über {c}')
                    p+=l
                if abs(p-v["takt"])>1e-6: print(n,k,feld,"Takt",b+1,"Länge",p); fehler+=1
if fehler: sys.exit("nichts geschrieben")
open(f,'w').write(o+'}\n'); json.load(open(f)); print("geschrieben",len(o))
