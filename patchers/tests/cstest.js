// Test driver for patchers/tests/test_*.maxpat.
// [js cstest.js <suite>] runs the suite on bang. Inputs arrive as "<tag> args...".
// Results go to the Max window and to out_<suite>.log beside the patcher.
autowatch = 1;
inlets = 1;
outlets = 1;

var suite = jsarguments[1] || "none";
var P = null;               // the patcher
var maxdir = "", posixdir = "";
var inbox = [];             // {tag, args, t}
var Q = [];                 // [delay ms, fn]
var task = null;
var npass = 0, nfail = 0;
var t0 = 0;

// ---- harness ----

function now() { return new Date().getTime() - t0; }

function logline(s) {
	post("cstest " + suite + ": " + s + "\n");
	var f = new File(maxdir + "/out_" + suite + ".log", "readwrite", "TEXT");
	if (!f.isopen) return;
	f.position = f.eof;
	f.writeline(s);
	f.close();
}

function ok(name, cond, detail) {
	if (cond) { npass++; logline("PASS " + name); }
	else { nfail++; logline("FAIL " + name + (detail !== undefined ? ": " + detail : "")); }
}

function near(name, got, want, tol) {
	var good = typeof got === "number" && Math.abs(got - want) <= (tol || 1e-6);
	ok(name, good, "got " + got + ", want " + want);
}

function at(ms, fn) { Q.push([ms, fn]); }

function tick() {
	var s = Q.shift();
	if (!s) return;
	try { s[1](); } catch (e) { ok("step at " + now() + " ms", false, String(e)); }
	if (Q.length) task.schedule(Q[0][0]); else finish();
}

function finish() {
	var summary = suite + ": " + npass + " passed, " + nfail + " failed";
	logline("SUMMARY " + summary);
	outlet(0, "set", summary);
}

function send(name) {
	var o = P.getnamed(name);
	if (!o) { ok("object " + name, false, "missing"); return; }
	o.message.apply(o, Array.prototype.slice.call(arguments, 1));
}

function clear() { inbox = []; }

// Events with this tag (and first argument, if given).
function events(tag, key) {
	var r = [];
	for (var i = 0; i < inbox.length; i++) {
		var e = inbox[i];
		if (e.tag === tag && (key === undefined || e.args[0] === key)) r.push(e);
	}
	return r;
}

// True if a `later` event arrives after the first `first` event. Every start sends
// "done" (the previous performance stops) before "compiled".
function after(first, later) {
	var seen = false;
	for (var i = 0; i < inbox.length; i++) {
		if (inbox[i].tag === first) seen = true;
		else if (seen && inbox[i].tag === later) return true;
	}
	return false;
}

function last(tag, key) {
	var r = events(tag, key);
	return r.length ? r[r.length - 1] : null;
}

// Last value of a "msg <key> <value>" reply, or undefined.
function lastval(key) {
	var e = last("msg", key);
	return e ? e.args[e.args.length - 1] : undefined;
}

// Last float from an outlet tag such as out1.
function lastnum(tag) {
	var e = last(tag);
	return e ? e.args[0] : undefined;
}

// Send, wait, then check: one pair of steps.
function ask(sendfn, checkfn, ms) {
	at(60, function () { clear(); sendfn(); });
	at(ms || 150, checkfn);
}

function evalcheck(name, code, want, tol) {
	ask(function () { send("cs", "evalcode", code); },
	    function () { near(name, lastval("evalcode"), want, tol); });
}

function rsidx(name, table, index, want, tol) {
	ask(function () { send("cs", "rsidx", table, index); },
	    function () {
	    	var e = last("msg", "rsidx");
	    	if (want === null) { ok(name, e === null, e ? "got " + e.args.join(" ") : ""); return; }
	    	var good = e && e.args[1] === table && e.args[2] === index;
	    	if (!good) { ok(name, false, e ? "got " + e.args.join(" ") : "no reply"); return; }
	    	near(name, e.args[3], want, tol);
	    });
}

function fsize(path) {
	var f = new File(path, "read");
	if (!f.isopen) return -1;
	var n = f.eof;
	f.close();
	return n;
}

function truncate(path) {
	var f = new File(path, "write");
	if (f.isopen) { f.eof = 0; f.close(); }
}

function dsp(on) { send(on ? "dspon" : "dspoff", "bang"); }

// ---- inputs ----

function anything() {
	var args = arrayfromargs(arguments);
	if (args[0] === "list") args.shift();
	inbox.push({ tag: messagename, args: args, t: now() });
}

function bang() {
	P = this.patcher;
	var fp = P.filepath;
	if (!fp) { post("cstest: save the patcher first\n"); return; }
	maxdir = fp.substring(0, fp.lastIndexOf("/"));
	posixdir = maxdir.replace(/^[^\/:]*:/, "");
	truncate(maxdir + "/out_" + suite + ".log");
	npass = nfail = 0;
	inbox = [];
	Q = [];
	t0 = new Date().getTime();
	outlet(0, "set", suite + ": running");
	var build = SUITES[suite];
	if (!build) { ok("suite " + suite, false, "unknown"); finish(); return; }
	build();
	task = new Task(tick, this);
	task.schedule(Q[0][0]);
}

// ---- suites ----

var SUITES = {};

function start(args) {
	at(100, function () {
		if (args) send("cs", "csound", args);
		send("cs", "start");
	});
	at(800, function () { ok("compiled", events("compiled").length > 0); });
}

// Audio through csound~ with DSP on: signals, channels, score, MIDI, bypass.
SUITES.audio = function () {
	var orc = [
		'chn_k "gain", 1',
		'chn_k "level", 2',
		'chnset 0.5, "gain"',
		'massign 0, 3',
		'instr 1',
		'  a1, a2 ins',
		'  kg chnget "gain"',
		'  outs a1 * kg + 0.25, a2 + 0.1',
		'  chnset kg * 2, "level"',
		'endin',
		'instr 2',
		'  outvalue "hit", p4',
		'endin',
		'instr 3',
		'  inote notnum',
		'  outvalue "note", inote',
		'endin',
		'instr 4',
		'  noteondur 1, 64, 90, 0.05',
		'endin',
		''].join("\n");

	at(10, function () { dsp(1); });
	start("-Q0");
	at(50, function () { send("cs", "orc", orc); });
	at(300, function () { send("cs", "score", "i1 0 -1"); });
	at(600, function () {
		near("signal inlet 1 to outlet 1", lastnum("out1"), 0.45, 1e-6);
		near("signal inlet 2 to outlet 2", lastnum("out2"), -0.1, 1e-6);
		near("output channel level", lastval("level"), 1, 1e-6);
		send("cs", "c", "gain", 1);
	});
	at(400, function () {
		near("control channel gain", lastnum("out1"), 0.65, 1e-6);
		near("output channel follows gain", lastval("level"), 2, 1e-6);
		clear();
		send("cs", "e", "i2 0 0.1 7");
	});
	at(400, function () { near("e event during performance", lastval("hit"), 7, 1e-6); });
	at(60, function () { clear(); send("cs", "score", "i2 0 0.05 8\ni2 0.2 0.05 9"); });
	at(700, function () {
		var h8 = null, h9 = null, hits = events("msg", "hit");
		for (var i = 0; i < hits.length; i++) {
			if (hits[i].args[1] === 8 && h8 === null) h8 = hits[i].t;
			if (hits[i].args[1] === 9 && h9 === null) h9 = hits[i].t;
		}
		ok("score text: both events", h8 !== null && h9 !== null);
		if (h8 !== null && h9 !== null)
			ok("score text: second event 200 ms later", h9 - h8 >= 120 && h9 - h8 <= 350, (h9 - h8) + " ms");
	});
	evalcheck("evalcode during performance", "return 6 * 7", 42);
	at(60, function () { clear(); send("cs", "int", 144); send("cs", "int", 60); send("cs", "int", 100); });
	at(400, function () { near("MIDI in: int bytes", lastval("note"), 60, 0); send("cs", "int", 128); send("cs", "int", 60); send("cs", "int", 0); });
	at(60, function () { clear(); send("cs", "midi", 144, 62, 100); });
	at(400, function () { near("MIDI in: midi message", lastval("note"), 62, 0); send("cs", "midi", 128, 62, 0); });
	at(60, function () { clear(); send("cs", "e", "i4 0 0.1"); });
	at(500, function () {
		var b = events("midi"), s = [];
		for (var i = 0; i < b.length; i++) s.push(b[i].args[0]);
		ok("MIDI out: note on 144 64 90", s.join(" ").indexOf("144 64 90") >= 0, "bytes [" + s.join(" ") + "]");
		send("cs", "bypass", 1);
	});
	at(400, function () {
		near("bypass: outlet 1 = inlet 1", lastnum("out1"), 0.4, 1e-6);
		near("bypass: outlet 2 = inlet 2", lastnum("out2"), -0.2, 1e-6);
		near("bypass, 1 in 2 out: outlet 1 = inlet", lastnum("b1"), 0.4, 1e-6);
		near("bypass, 1 in 2 out: outlet 2 silent", lastnum("b2"), 0, 0);
		send("cs", "bypass", 0);
	});
	at(400, function () { near("bypass off: Csound output again", lastnum("out1"), 0.65, 1e-6); clear(); send("cs", "stop"); });
	at(500, function () {
		ok("stop: done bang", events("done").length > 0);
		near("stop: outlet 1 silent", lastnum("out1"), 0, 0);
		dsp(0);
	});
};

// Table messages with DSP off.
SUITES.tables = function () {
	var wav = posixdir + "/fixtures/ramp.wav";
	// ramp.wav: 1024 Hz, mono, 16 bit, 200 frames; frame k = (k - 100) / 256.
	function raw(k) { return (k - 100) / 256; }
	start();
	at(50, function () {
		send("cs", "orc", [
			"gi1 ftgen 1, 0, 8, -2, 0",
			"gi2 ftgen 2, 0, 16, -7, 0, 16, 1",
			"gi7 ftgen 7, 0, 64, -2, 0", ""].join("\n"));
		new Buffer("cstest_tb").send("sizeinsamps", 32);
		new Buffer("cstest_tb2").send("sizeinsamps", 8);
		new Buffer("cstest_src").send("sizeinsamps", 10);
	});
	at(300, function () {
		var src = new Buffer("cstest_src"), v = [];
		for (var i = 0; i < 10; i++) v.push((i + 1) * 0.1);
		src.poke(1, 0, v);
		send("cs", "wsidx", 1, 3, 0.75);
	});
	rsidx("wsidx then rsidx", 1, 3, 0.75);
	rsidx("rsidx past the end: no reply", 1, 8, null);
	rsidx("rsidx missing table: no reply", 99, 0, null);
	evalcheck("ftlen of table 7", "return ftlen(7)", 64);

	at(60, function () { send("cs", "writebuf", 2, 1, "cstest_tb"); });
	at(100, function () {
		var b = new Buffer("cstest_tb"), bad = [];
		for (var i = 0; i < 16; i++) if (Math.abs(b.peek(1, i) - i / 16) > 1e-6) bad.push(i);
		ok("writebuf: table 2 into buffer~", bad.length === 0, "frames " + bad.join(" "));
		near("writebuf: frame past the table untouched", b.peek(1, 16), 0, 0);
		send("cs", "writebuf", 2, 1, "cstest_tb2", -4, -3);
	});
	at(100, function () {
		var b = new Buffer("cstest_tb2");
		near("writebuf offset -4 frames: frame 0", b.peek(1, 0), 4 / 16, 1e-6);
		near("writebuf length -3 frames: frame 2", b.peek(1, 2), 6 / 16, 1e-6);
		near("writebuf length -3 frames: frame 3 untouched", b.peek(1, 3), 0, 0);
		send("cs", "readbuf", 3, 1, "cstest_src");
	});
	evalcheck("readbuf: new table 3 size", "return ftlen(3)", 16);
	rsidx("readbuf: table 3 index 0", 3, 0, 0.1, 1e-6);
	rsidx("readbuf: table 3 index 9", 3, 9, 1.0, 1e-6);
	rsidx("readbuf: table 3 index 10 zero", 3, 10, 0, 0);
	at(60, function () { send("cs", "readbuf", 4, 1, "cstest_src", -2, -5); });
	evalcheck("readbuf -2 -5: table 4 size", "return ftlen(4)", 8);
	rsidx("readbuf -2 -5: index 0 is frame 2", 4, 0, 0.3, 1e-6);
	rsidx("readbuf -2 -5: index 4 is frame 6", 4, 4, 0.7, 1e-6);
	rsidx("readbuf -2 -5: index 5 zero", 4, 5, 0, 0);
	at(60, function () { send("cs", "readbuf", 1, 1, "cstest_src"); });
	evalcheck("readbuf into table 1: size kept", "return ftlen(1)", 8);
	rsidx("readbuf into table 1: index 7", 1, 7, 0.8, 1e-6);

	at(60, function () { send("cs", "loadsamp", 7, 1, wav); });
	rsidx("loadsamp raw: index 0", 7, 0, raw(0));
	rsidx("loadsamp raw: index 63", 7, 63, raw(63));
	evalcheck("loadsamp raw: size kept", "return ftlen(7)", 64);
	at(60, function () { send("cs", "loadsamp", 7, 1, wav, 0.0625); });
	rsidx("loadsamp offset 0.0625 s: index 0 is frame 64", 7, 0, raw(64));
	at(60, function () { send("cs", "loadsamp", -8, 1, wav); });
	evalcheck("loadsamp -8: new size", "return ftlen(8)", 256);
	rsidx("loadsamp -8 normalized: index 0", 8, 0, -1);
	rsidx("loadsamp -8 normalized: index 150", 8, 150, 0.5);
	rsidx("loadsamp -8: index 200 past the file", 8, 200, 0, 0);
	at(60, function () { send("cs", "loadsamp", -9, 1, wav, 0.0625, 0.03125); });
	evalcheck("loadsamp -9 length 0.03125 s: size", "return ftlen(9)", 32);
	rsidx("loadsamp -9 offset 0.0625 s: index 0", 9, 0, -1);
	at(60, function () { send("cs", "loadsamp", 7, 1, "fixtures/ramp.wav"); });
	rsidx("loadsamp relative path", 7, 0, raw(0));
	at(60, function () { send("cs", "wsidx", 7, 0, 0.5); send("cs", "loadsamp", 7, 1, "missing.wav"); });
	rsidx("loadsamp missing file: table unchanged", 7, 0, 0.5);
	at(60, function () { clear(); send("cs", "stop"); });
	at(300, function () { ok("stop: done bang", events("done").length > 0); });
};

// Record, write, read and play back the sequencer, with DSP on.
SUITES.sequencer = function () {
	var orc = [
		'chn_k "freq", 1',
		'chn_k "fecho", 2',
		'massign 0, 3',
		'instr 1',
		'  outvalue "ev", p4',
		'endin',
		'instr 3',
		'  inote notnum',
		'  outvalue "note", inote',
		'endin',
		'instr 9',
		'  kf chnget "freq"',
		'  chnset kf, "fecho"',
		'endin',
		''].join("\n");

	// First time of msg <key> <value>, or null.
	function when(key, value) {
		var r = events("msg", key);
		for (var i = 0; i < r.length; i++) if (r[i].args[1] === value) return r[i].t;
		return null;
	}

	function playback(label, file, gap, tol) {
		at(60, function () { send("cs", "c", "freq", 0); send("cs", "read", file); });
		at(400, function () { clear(); send("cs", "playstart"); });
		at(gap + 900, function () {
			var e1 = when("ev", 1), f5 = when("fecho", 5), n60 = when("note", 60), e2 = when("ev", 2);
			ok(label + ": score event 1", e1 !== null);
			ok(label + ": control event freq 5", f5 !== null);
			ok(label + ": MIDI note 60", n60 !== null);
			ok(label + ": score event 2", e2 !== null);
			if (e1 !== null && e2 !== null)
				ok(label + ": event 2 " + gap + " ms after event 1", Math.abs(e2 - e1 - gap) <= tol, (e2 - e1) + " ms");
			if (e1 !== null && f5 !== null && e2 !== null)
				ok(label + ": order", e1 < f5 && f5 < e2);
			send("cs", "playstop");
		});
	}

	at(10, function () { dsp(1); });
	start();
	at(50, function () { send("cs", "orc", orc); });
	at(300, function () { send("cs", "score", "i9 0 -1"); send("cs", "c", "freq", 0); });
	at(300, function () { clear(); send("cs", "recordstart"); });
	at(100, function () { send("cs", "e", "i1 0 0.01 1"); });
	at(300, function () { send("cs", "c", "freq", 5); });
	at(300, function () { send("cs", "int", 144); send("cs", "int", 60); send("cs", "int", 100); });
	at(50, function () { send("cs", "int", 128); send("cs", "int", 60); send("cs", "int", 0); });
	at(250, function () { send("cs", "e", "i1 0 0.01 2"); });
	at(200, function () {
		send("cs", "recordstop");
		ok("live: score events", when("ev", 1) !== null && when("ev", 2) !== null);
		ok("live: control channel", when("fecho", 5) !== null);
		ok("live: MIDI note", when("note", 60) !== null);
	});
	at(60, function () {
		send("cs", "write", maxdir + "/out_seq.json");
		send("cs", "write", maxdir + "/out_seq.xml");
		send("cs", "write", maxdir + "/out_seq.seq");
		send("cs", "write", "out_seq_relative.json");
	});
	at(500, function () {
		ok("write json", fsize(maxdir + "/out_seq.json") > 0);
		ok("write xml", fsize(maxdir + "/out_seq.xml") > 0);
		ok("write binary", fsize(maxdir + "/out_seq.seq") > 0);
		ok("write relative path lands beside the patcher", fsize(maxdir + "/out_seq_relative.json") > 0);
	});
	playback("json", maxdir + "/out_seq.json", 900, 150);
	playback("xml", maxdir + "/out_seq.xml", 900, 150);
	playback("binary", maxdir + "/out_seq.seq", 900, 150);
	at(60, function () { send("cs", "tempo", 2); });
	playback("tempo 2", maxdir + "/out_seq.json", 450, 120);
	at(60, function () { send("cs", "tempo", 1); clear(); send("cs", "stop"); });
	at(400, function () { ok("stop: done bang", events("done").length > 0); dsp(0); });
};

// Render a csd to a file with DSP off.
SUITES.render = function () {
	var out = maxdir + "/out_render.wav";
	at(10, function () { truncate(out); });
	at(50, function () {
		send("cs", "csound", "-W", "-o", posixdir + "/out_render.wav", posixdir + "/fixtures/render.csd");
		send("cs", "start");
	});
	at(2000, function () {
		ok("compiled", events("compiled").length > 0);
		ok("done bang when the score ends", after("compiled", "done"));
		new Buffer("cstest_render").send("replace", out);
	});
	at(500, function () {
		var b = new Buffer("cstest_render"), n = b.framecount();
		// 0.5 s at 44100 Hz, in whole ksmps blocks of 32 frames.
		ok("file holds 0.5 s at 44100 Hz", Math.abs(n - 22050) <= 32, n + " frames");
		var peak = 0, v = n > 0 ? b.peek(1, 0, n) : [];
		for (var i = 0; i < v.length; i++) peak = Math.max(peak, Math.abs(v[i]));
		near("peak amplitude 0.5", peak, 0.5, 0.01);
	});
	// "-o" inside a file name is not the -o flag: this performs (DSP off: idle) instead of rendering.
	at(60, function () {
		clear();
		send("cs", "csound", posixdir + "/fixtures/score-osc.csd");
		send("cs", "start");
	});
	at(1500, function () {
		ok("score-osc.csd compiles", events("compiled").length > 0);
		ok("score-osc.csd is not rendered", !after("compiled", "done"));
		send("cs", "stop");
	});
};

// csnd_code spans into csound~, with DSP on. The UI checks are manual: see the patcher.
SUITES.editor = function () {
	at(10, function () { dsp(1); });
	start();
	at(60, function () { send("cs", "orc", "giMark init 0\n"); });
	at(200, function () { clear(); send("ed_ins", "evalblock"); });
	at(300, function () {
		var e = last("ed");
		ok("evalblock in an instr sends orc", e && e.args[0] === "orc", e ? e.args[0] : "nothing");
		ok("evalblock sends the whole instr", e && /^instr 2\n[\s\S]*endin\n$/.test(e.args[1]), e ? JSON.stringify(e.args[1]) : "");
		send("cs", "e", "i2 0 0.05");
	});
	evalcheck("instr from csnd_code runs", "return giMark", 77);
	at(60, function () { clear(); send("ed_csd", "eval"); });
	at(500, function () {
		var e = last("ed");
		ok("eval of a csd document sends csd", e && e.args[0] === "csd", e ? e.args[0] : "nothing");
	});
	evalcheck("csd from csnd_code compiles and plays its score", "return giMark", 9);
	at(60, function () { clear(); send("ed_sco", "evalblock"); });
	at(400, function () {
		var e = last("ed");
		ok("evalblock in CsScore sends score", e && e.args[0] === "score", e ? e.args[0] : "nothing");
		ok("score line text", e && e.args[1] === "i1 0 0.05 12\n", e ? JSON.stringify(e.args[1]) : "");
	});
	evalcheck("score line from csnd_code plays", "return giMark", 12);
	at(60, function () { send("cs", "stop"); });
	at(300, function () { dsp(0); });
};
