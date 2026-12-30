var $jscomp = $jscomp || {};
$jscomp.scope = {};
$jscomp.createTemplateTagFirstArg = function(a) {
  return a.raw = a;
};
$jscomp.createTemplateTagFirstArgWithRaw = function(a, b) {
  a.raw = b;
  return a;
};
$jscomp.owns = function(a, b) {
  return Object.prototype.hasOwnProperty.call(a, b);
};
$jscomp.ASSUME_ES5 = !1;
$jscomp.ASSUME_NO_NATIVE_MAP = !1;
$jscomp.ASSUME_NO_NATIVE_SET = !1;
$jscomp.SIMPLE_FROUND_POLYFILL = !1;
$jscomp.ISOLATE_POLYFILLS = !1;
$jscomp.FORCE_POLYFILL_PROMISE = !1;
$jscomp.FORCE_POLYFILL_PROMISE_WHEN_NO_UNHANDLED_REJECTION = !1;
$jscomp.defineProperty = $jscomp.ASSUME_ES5 || "function" == typeof Object.defineProperties ? Object.defineProperty : function(a, b, c) {
  if (a == Array.prototype || a == Object.prototype) {
    return a;
  }
  a[b] = c.value;
  return a;
};
$jscomp.getGlobal = function(a) {
  a = ["object" == typeof globalThis && globalThis, a, "object" == typeof window && window, "object" == typeof self && self, "object" == typeof global && global,];
  for (var b = 0; b < a.length; ++b) {
    var c = a[b];
    if (c && c.Math == Math) {
      return c;
    }
  }
  throw Error("Cannot find global object");
};
$jscomp.global = $jscomp.getGlobal(this);
$jscomp.IS_SYMBOL_NATIVE = "function" === typeof Symbol && "symbol" === typeof Symbol("x");
$jscomp.TRUST_ES6_POLYFILLS = !$jscomp.ISOLATE_POLYFILLS || $jscomp.IS_SYMBOL_NATIVE;
$jscomp.polyfills = {};
$jscomp.propertyToPolyfillSymbol = {};
$jscomp.POLYFILL_PREFIX = "$jscp$";
var $jscomp$lookupPolyfilledValue = function(a, b, c) {
  if (!c || null != a) {
    c = $jscomp.propertyToPolyfillSymbol[b];
    if (null == c) {
      return a[b];
    }
    c = a[c];
    return void 0 !== c ? c : a[b];
  }
};
$jscomp.polyfill = function(a, b, c, d) {
  b && ($jscomp.ISOLATE_POLYFILLS ? $jscomp.polyfillIsolated(a, b, c, d) : $jscomp.polyfillUnisolated(a, b, c, d));
};
$jscomp.polyfillUnisolated = function(a, b, c, d) {
  c = $jscomp.global;
  a = a.split(".");
  for (d = 0; d < a.length - 1; d++) {
    var e = a[d];
    if (!(e in c)) {
      return;
    }
    c = c[e];
  }
  a = a[a.length - 1];
  d = c[a];
  b = b(d);
  b != d && null != b && $jscomp.defineProperty(c, a, {configurable:!0, writable:!0, value:b});
};
$jscomp.polyfillIsolated = function(a, b, c, d) {
  var e = a.split(".");
  a = 1 === e.length;
  d = e[0];
  d = !a && d in $jscomp.polyfills ? $jscomp.polyfills : $jscomp.global;
  for (var g = 0; g < e.length - 1; g++) {
    var f = e[g];
    if (!(f in d)) {
      return;
    }
    d = d[f];
  }
  e = e[e.length - 1];
  c = $jscomp.IS_SYMBOL_NATIVE && "es6" === c ? d[e] : null;
  b = b(c);
  null != b && (a ? $jscomp.defineProperty($jscomp.polyfills, e, {configurable:!0, writable:!0, value:b}) : b !== c && (void 0 === $jscomp.propertyToPolyfillSymbol[e] && (c = 1E9 * Math.random() >>> 0, $jscomp.propertyToPolyfillSymbol[e] = $jscomp.IS_SYMBOL_NATIVE ? $jscomp.global.Symbol(e) : $jscomp.POLYFILL_PREFIX + c + "$" + e), $jscomp.defineProperty(d, $jscomp.propertyToPolyfillSymbol[e], {configurable:!0, writable:!0, value:b})));
};
$jscomp.assign = $jscomp.TRUST_ES6_POLYFILLS && "function" == typeof Object.assign ? Object.assign : function(a, b) {
  for (var c = 1; c < arguments.length; c++) {
    var d = arguments[c];
    if (d) {
      for (var e in d) {
        $jscomp.owns(d, e) && (a[e] = d[e]);
      }
    }
  }
  return a;
};
$jscomp.polyfill("Object.assign", function(a) {
  return a || $jscomp.assign;
}, "es6", "es3");
$jscomp.polyfill("globalThis", function(a) {
  return a || $jscomp.global;
}, "es_2020", "es3");
$jscomp.checkStringArgs = function(a, b, c) {
  if (null == a) {
    throw new TypeError("The 'this' value for String.prototype." + c + " must not be null or undefined");
  }
  if (b instanceof RegExp) {
    throw new TypeError("First argument to String.prototype." + c + " must not be a regular expression");
  }
  return a + "";
};
$jscomp.polyfill("String.prototype.startsWith", function(a) {
  return a ? a : function(b, c) {
    var d = $jscomp.checkStringArgs(this, b, "startsWith");
    b += "";
    var e = d.length, g = b.length;
    c = Math.max(0, Math.min(c | 0, d.length));
    for (var f = 0; f < g && c < e;) {
      if (d[c++] != b[f++]) {
        return !1;
      }
    }
    return f >= g;
  };
}, "es6", "es3");
$jscomp.arrayIteratorImpl = function(a) {
  var b = 0;
  return function() {
    return b < a.length ? {done:!1, value:a[b++],} : {done:!0};
  };
};
$jscomp.arrayIterator = function(a) {
  return {next:$jscomp.arrayIteratorImpl(a)};
};
$jscomp.makeIterator = function(a) {
  var b = "undefined" != typeof Symbol && Symbol.iterator && a[Symbol.iterator];
  if (b) {
    return b.call(a);
  }
  if ("number" == typeof a.length) {
    return $jscomp.arrayIterator(a);
  }
  throw Error(String(a) + " is not an iterable or ArrayLike");
};
$jscomp.polyfill("Promise", function(a) {
  function b() {
    this.batch_ = null;
  }
  function c(f) {
    return f instanceof e ? f : new e(function(h, k) {
      h(f);
    });
  }
  if (a && (!($jscomp.FORCE_POLYFILL_PROMISE || $jscomp.FORCE_POLYFILL_PROMISE_WHEN_NO_UNHANDLED_REJECTION && "undefined" === typeof $jscomp.global.PromiseRejectionEvent) || !$jscomp.global.Promise || -1 === $jscomp.global.Promise.toString().indexOf("[native code]"))) {
    return a;
  }
  b.prototype.asyncExecute = function(f) {
    if (null == this.batch_) {
      this.batch_ = [];
      var h = this;
      this.asyncExecuteFunction(function() {
        h.executeBatch_();
      });
    }
    this.batch_.push(f);
  };
  var d = $jscomp.global.setTimeout;
  b.prototype.asyncExecuteFunction = function(f) {
    d(f, 0);
  };
  b.prototype.executeBatch_ = function() {
    for (; this.batch_ && this.batch_.length;) {
      var f = this.batch_;
      this.batch_ = [];
      for (var h = 0; h < f.length; ++h) {
        var k = f[h];
        f[h] = null;
        try {
          k();
        } catch (l) {
          this.asyncThrow_(l);
        }
      }
    }
    this.batch_ = null;
  };
  b.prototype.asyncThrow_ = function(f) {
    this.asyncExecuteFunction(function() {
      throw f;
    });
  };
  var e = function(f) {
    this.state_ = 0;
    this.result_ = void 0;
    this.onSettledCallbacks_ = [];
    this.isRejectionHandled_ = !1;
    var h = this.createResolveAndReject_();
    try {
      f(h.resolve, h.reject);
    } catch (k) {
      h.reject(k);
    }
  };
  e.prototype.createResolveAndReject_ = function() {
    function f(l) {
      return function(m) {
        k || (k = !0, l.call(h, m));
      };
    }
    var h = this, k = !1;
    return {resolve:f(this.resolveTo_), reject:f(this.reject_)};
  };
  e.prototype.resolveTo_ = function(f) {
    if (f === this) {
      this.reject_(new TypeError("A Promise cannot resolve to itself"));
    } else if (f instanceof e) {
      this.settleSameAsPromise_(f);
    } else {
      a: {
        switch(typeof f) {
          case "object":
            var h = null != f;
            break a;
          case "function":
            h = !0;
            break a;
          default:
            h = !1;
        }
      }
      h ? this.resolveToNonPromiseObj_(f) : this.fulfill_(f);
    }
  };
  e.prototype.resolveToNonPromiseObj_ = function(f) {
    var h = void 0;
    try {
      h = f.then;
    } catch (k) {
      this.reject_(k);
      return;
    }
    "function" == typeof h ? this.settleSameAsThenable_(h, f) : this.fulfill_(f);
  };
  e.prototype.reject_ = function(f) {
    this.settle_(2, f);
  };
  e.prototype.fulfill_ = function(f) {
    this.settle_(1, f);
  };
  e.prototype.settle_ = function(f, h) {
    if (0 != this.state_) {
      throw Error("Cannot settle(" + f + ", " + h + "): Promise already settled in state" + this.state_);
    }
    this.state_ = f;
    this.result_ = h;
    2 === this.state_ && this.scheduleUnhandledRejectionCheck_();
    this.executeOnSettledCallbacks_();
  };
  e.prototype.scheduleUnhandledRejectionCheck_ = function() {
    var f = this;
    d(function() {
      if (f.notifyUnhandledRejection_()) {
        var h = $jscomp.global.console;
        "undefined" !== typeof h && h.error(f.result_);
      }
    }, 1);
  };
  e.prototype.notifyUnhandledRejection_ = function() {
    if (this.isRejectionHandled_) {
      return !1;
    }
    var f = $jscomp.global.CustomEvent, h = $jscomp.global.Event, k = $jscomp.global.dispatchEvent;
    if ("undefined" === typeof k) {
      return !0;
    }
    "function" === typeof f ? f = new f("unhandledrejection", {cancelable:!0}) : "function" === typeof h ? f = new h("unhandledrejection", {cancelable:!0}) : (f = $jscomp.global.document.createEvent("CustomEvent"), f.initCustomEvent("unhandledrejection", !1, !0, f));
    f.promise = this;
    f.reason = this.result_;
    return k(f);
  };
  e.prototype.executeOnSettledCallbacks_ = function() {
    if (null != this.onSettledCallbacks_) {
      for (var f = 0; f < this.onSettledCallbacks_.length; ++f) {
        g.asyncExecute(this.onSettledCallbacks_[f]);
      }
      this.onSettledCallbacks_ = null;
    }
  };
  var g = new b();
  e.prototype.settleSameAsPromise_ = function(f) {
    var h = this.createResolveAndReject_();
    f.callWhenSettled_(h.resolve, h.reject);
  };
  e.prototype.settleSameAsThenable_ = function(f, h) {
    var k = this.createResolveAndReject_();
    try {
      f.call(h, k.resolve, k.reject);
    } catch (l) {
      k.reject(l);
    }
  };
  e.prototype.then = function(f, h) {
    function k(p, q) {
      return "function" == typeof p ? function(r) {
        try {
          l(p(r));
        } catch (t) {
          m(t);
        }
      } : q;
    }
    var l, m, n = new e(function(p, q) {
      l = p;
      m = q;
    });
    this.callWhenSettled_(k(f, l), k(h, m));
    return n;
  };
  e.prototype.catch = function(f) {
    return this.then(void 0, f);
  };
  e.prototype.callWhenSettled_ = function(f, h) {
    function k() {
      switch(l.state_) {
        case 1:
          f(l.result_);
          break;
        case 2:
          h(l.result_);
          break;
        default:
          throw Error("Unexpected state: " + l.state_);
      }
    }
    var l = this;
    null == this.onSettledCallbacks_ ? g.asyncExecute(k) : this.onSettledCallbacks_.push(k);
    this.isRejectionHandled_ = !0;
  };
  e.resolve = c;
  e.reject = function(f) {
    return new e(function(h, k) {
      k(f);
    });
  };
  e.race = function(f) {
    return new e(function(h, k) {
      for (var l = $jscomp.makeIterator(f), m = l.next(); !m.done; m = l.next()) {
        c(m.value).callWhenSettled_(h, k);
      }
    });
  };
  e.all = function(f) {
    var h = $jscomp.makeIterator(f), k = h.next();
    return k.done ? c([]) : new e(function(l, m) {
      function n(r) {
        return function(t) {
          p[r] = t;
          q--;
          0 == q && l(p);
        };
      }
      var p = [], q = 0;
      do {
        p.push(void 0), q++, c(k.value).callWhenSettled_(n(p.length - 1), m), k = h.next();
      } while (!k.done);
    });
  };
  return e;
}, "es6", "es3");
$jscomp.polyfill("Object.is", function(a) {
  return a ? a : function(b, c) {
    return b === c ? 0 !== b || 1 / b === 1 / c : b !== b && c !== c;
  };
}, "es6", "es3");
$jscomp.polyfill("Array.prototype.includes", function(a) {
  return a ? a : function(b, c) {
    var d = this;
    d instanceof String && (d = String(d));
    var e = d.length;
    c = c || 0;
    for (0 > c && (c = Math.max(c + e, 0)); c < e; c++) {
      var g = d[c];
      if (g === b || Object.is(g, b)) {
        return !0;
      }
    }
    return !1;
  };
}, "es7", "es3");
$jscomp.polyfill("String.prototype.includes", function(a) {
  return a ? a : function(b, c) {
    return -1 !== $jscomp.checkStringArgs(this, b, "includes").indexOf(b, c || 0);
  };
}, "es6", "es3");
$jscomp.initSymbol = function() {
};
$jscomp.polyfill("Symbol", function(a) {
  if (a) {
    return a;
  }
  var b = function(g, f) {
    this.$jscomp$symbol$id_ = g;
    $jscomp.defineProperty(this, "description", {configurable:!0, writable:!0, value:f});
  };
  b.prototype.toString = function() {
    return this.$jscomp$symbol$id_;
  };
  var c = "jscomp_symbol_" + (1E9 * Math.random() >>> 0) + "_", d = 0, e = function(g) {
    if (this instanceof e) {
      throw new TypeError("Symbol is not a constructor");
    }
    return new b(c + (g || "") + "_" + d++, g);
  };
  return e;
}, "es6", "es3");
$jscomp.polyfill("Symbol.iterator", function(a) {
  if (a) {
    return a;
  }
  a = Symbol("Symbol.iterator");
  for (var b = "Array Int8Array Uint8Array Uint8ClampedArray Int16Array Uint16Array Int32Array Uint32Array Float32Array Float64Array".split(" "), c = 0; c < b.length; c++) {
    var d = $jscomp.global[b[c]];
    "function" === typeof d && "function" != typeof d.prototype[a] && $jscomp.defineProperty(d.prototype, a, {configurable:!0, writable:!0, value:function() {
      return $jscomp.iteratorPrototype($jscomp.arrayIteratorImpl(this));
    }});
  }
  return a;
}, "es6", "es3");
$jscomp.iteratorPrototype = function(a) {
  a = {next:a};
  a[Symbol.iterator] = function() {
    return this;
  };
  return a;
};
$jscomp.iteratorFromArray = function(a, b) {
  a instanceof String && (a += "");
  var c = 0, d = !1, e = {next:function() {
    if (!d && c < a.length) {
      var g = c++;
      return {value:b(g, a[g]), done:!1};
    }
    d = !0;
    return {done:!0, value:void 0};
  }};
  e[Symbol.iterator] = function() {
    return e;
  };
  return e;
};
$jscomp.polyfill("Array.prototype.keys", function(a) {
  return a ? a : function() {
    return $jscomp.iteratorFromArray(this, function(b) {
      return b;
    });
  };
}, "es6", "es3");
$jscomp.polyfill("Math.clz32", function(a) {
  return a ? a : function(b) {
    b = Number(b) >>> 0;
    if (0 === b) {
      return 32;
    }
    var c = 0;
    0 === (b & 4294901760) && (b <<= 16, c += 16);
    0 === (b & 4278190080) && (b <<= 8, c += 8);
    0 === (b & 4026531840) && (b <<= 4, c += 4);
    0 === (b & 3221225472) && (b <<= 2, c += 2);
    0 === (b & 2147483648) && c++;
    return c;
  };
}, "es6", "es3");
var Module = "undefined" != typeof Module ? Module : {};
"undefined" == typeof Object.assign && (Object.assign = function(a, b) {
  for (var c = 1; c < arguments.length; c++) {
    if (b = arguments[c]) {
      for (var d in b) {
        b.hasOwnProperty(d) && (a[d] = b[d]);
      }
    }
  }
  return a;
});
var moduleOverrides = Object.assign({}, Module), arguments_ = [], thisProgram = "./this.program", quit_ = function(a, b) {
  throw b;
}, ENVIRONMENT_IS_WEB = "object" == typeof window, ENVIRONMENT_IS_WORKER = "function" == typeof importScripts, ENVIRONMENT_IS_NODE = "object" == typeof process && "object" == typeof process.versions && "string" == typeof process.versions.node, scriptDirectory = "";
function locateFile(a) {
  return Module.locateFile ? Module.locateFile(a, scriptDirectory) : scriptDirectory + a;
}
var read_, readAsync, readBinary;
if (ENVIRONMENT_IS_NODE) {
  var fs = require("fs"), nodePath = require("path");
  scriptDirectory = ENVIRONMENT_IS_WORKER ? nodePath.dirname(scriptDirectory) + "/" : __dirname + "/";
  read_ = function(a, b) {
    a = isFileURI(a) ? new URL(a) : nodePath.normalize(a);
    return fs.readFileSync(a, b ? void 0 : "utf8");
  };
  readBinary = function(a) {
    a = read_(a, !0);
    a.buffer || (a = new Uint8Array(a));
    return a;
  };
  readAsync = function(a, b, c, d) {
    d = void 0 === d ? !0 : d;
    a = isFileURI(a) ? new URL(a) : nodePath.normalize(a);
    fs.readFile(a, d ? void 0 : "utf8", function(e, g) {
      e ? c(e) : b(d ? g.buffer : g);
    });
  };
  !Module.thisProgram && 1 < process.argv.length && (thisProgram = process.argv[1].replace(/\\/g, "/"));
  arguments_ = process.argv.slice(2);
  "undefined" != typeof module && (module.exports = Module);
  process.on("uncaughtException", function(a) {
    if (!("unwind" === a || a instanceof ExitStatus || a.context instanceof ExitStatus)) {
      throw a;
    }
  });
  var nodeMajor = process.versions.node.split(".")[0];
  if (15 > nodeMajor) {
    process.on("unhandledRejection", function(a) {
      throw a;
    });
  }
  quit_ = function(a, b) {
    process.exitCode = a;
    throw b;
  };
  Module.inspect = function() {
    return "[Emscripten Module object]";
  };
} else if (ENVIRONMENT_IS_WEB || ENVIRONMENT_IS_WORKER) {
  ENVIRONMENT_IS_WORKER ? scriptDirectory = self.location.href : "undefined" != typeof document && document.currentScript && (scriptDirectory = document.currentScript.src), scriptDirectory = 0 !== scriptDirectory.indexOf("blob:") ? scriptDirectory.substr(0, scriptDirectory.replace(/[?#].*/, "").lastIndexOf("/") + 1) : "", read_ = function(a) {
    var b = new XMLHttpRequest();
    b.open("GET", a, !1);
    b.send(null);
    return b.responseText;
  }, ENVIRONMENT_IS_WORKER && (readBinary = function(a) {
    var b = new XMLHttpRequest();
    b.open("GET", a, !1);
    b.responseType = "arraybuffer";
    b.send(null);
    return new Uint8Array(b.response);
  }), readAsync = function(a, b, c) {
    var d = new XMLHttpRequest();
    d.open("GET", a, !0);
    d.responseType = "arraybuffer";
    d.onload = function() {
      200 == d.status || 0 == d.status && d.response ? b(d.response) : c();
    };
    d.onerror = c;
    d.send(null);
  };
}
var out = Module.print || console.log.bind(console), err = Module.printErr || console.error.bind(console);
Object.assign(Module, moduleOverrides);
moduleOverrides = null;
Module.arguments && (arguments_ = Module.arguments);
Module.thisProgram && (thisProgram = Module.thisProgram);
Module.quit && (quit_ = Module.quit);
var wasmBinary;
Module.wasmBinary && (wasmBinary = Module.wasmBinary);
"object" != typeof WebAssembly && abort("no native wasm support detected");
"undefined" == typeof atob && ("undefined" != typeof global && "undefined" == typeof globalThis && (globalThis = global), globalThis.atob = function(a) {
  var b = "", c = 0;
  a = a.replace(/[^A-Za-z0-9\+\/=]/g, "");
  do {
    var d = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/=".indexOf(a.charAt(c++));
    var e = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/=".indexOf(a.charAt(c++));
    var g = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/=".indexOf(a.charAt(c++));
    var f = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/=".indexOf(a.charAt(c++));
    d = d << 2 | e >> 4;
    e = (e & 15) << 4 | g >> 2;
    var h = (g & 3) << 6 | f;
    b += String.fromCharCode(d);
    64 !== g && (b += String.fromCharCode(e));
    64 !== f && (b += String.fromCharCode(h));
  } while (c < a.length);
  return b;
});
var wasmMemory, ABORT = !1, EXITSTATUS;
function assert(a, b) {
  a || abort(b);
}
var HEAP8, HEAPU8, HEAP16, HEAPU16, HEAP32, HEAPU32, HEAPF32, HEAPF64;
function updateMemoryViews() {
  var a = wasmMemory.buffer;
  Module.HEAP8 = HEAP8 = new Int8Array(a);
  Module.HEAP16 = HEAP16 = new Int16Array(a);
  Module.HEAPU8 = HEAPU8 = new Uint8Array(a);
  Module.HEAPU16 = HEAPU16 = new Uint16Array(a);
  Module.HEAP32 = HEAP32 = new Int32Array(a);
  Module.HEAPU32 = HEAPU32 = new Uint32Array(a);
  Module.HEAPF32 = HEAPF32 = new Float32Array(a);
  Module.HEAPF64 = HEAPF64 = new Float64Array(a);
}
var __ATPRERUN__ = [], __ATINIT__ = [], __ATEXIT__ = [], __ATPOSTRUN__ = [], runtimeInitialized = !1;
function preRun() {
  if (Module.preRun) {
    for ("function" == typeof Module.preRun && (Module.preRun = [Module.preRun]); Module.preRun.length;) {
      addOnPreRun(Module.preRun.shift());
    }
  }
  callRuntimeCallbacks(__ATPRERUN__);
}
function initRuntime() {
  runtimeInitialized = !0;
  Module.noFSInit || FS.init.initialized || FS.init();
  FS.ignorePermissions = !1;
  TTY.init();
  callRuntimeCallbacks(__ATINIT__);
}
function postRun() {
  if (Module.postRun) {
    for ("function" == typeof Module.postRun && (Module.postRun = [Module.postRun]); Module.postRun.length;) {
      addOnPostRun(Module.postRun.shift());
    }
  }
  callRuntimeCallbacks(__ATPOSTRUN__);
}
function addOnPreRun(a) {
  __ATPRERUN__.unshift(a);
}
function addOnInit(a) {
  __ATINIT__.unshift(a);
}
function addOnPostRun(a) {
  __ATPOSTRUN__.unshift(a);
}
Math.imul || (Math.imul = function(a, b) {
  var c = a & 65535, d = b & 65535;
  return c * d + ((a >>> 16) * d + c * (b >>> 16) << 16) | 0;
});
if (!Math.fround) {
  var froundBuffer = new Float32Array(1);
  Math.fround = function(a) {
    froundBuffer[0] = a;
    return froundBuffer[0];
  };
}
Math.clz32 || (Math.clz32 = function(a) {
  var b = 32, c = a >> 16;
  c && (b -= 16, a = c);
  if (c = a >> 8) {
    b -= 8, a = c;
  }
  if (c = a >> 4) {
    b -= 4, a = c;
  }
  if (c = a >> 2) {
    b -= 2, a = c;
  }
  return a >> 1 ? b - 2 : b - a;
});
Math.trunc || (Math.trunc = function(a) {
  return 0 > a ? Math.ceil(a) : Math.floor(a);
});
var runDependencies = 0, runDependencyWatcher = null, dependenciesFulfilled = null;
function getUniqueRunDependency(a) {
  return a;
}
function addRunDependency(a) {
  runDependencies++;
  Module.monitorRunDependencies && Module.monitorRunDependencies(runDependencies);
}
function removeRunDependency(a) {
  runDependencies--;
  Module.monitorRunDependencies && Module.monitorRunDependencies(runDependencies);
  0 == runDependencies && (null !== runDependencyWatcher && (clearInterval(runDependencyWatcher), runDependencyWatcher = null), dependenciesFulfilled && (a = dependenciesFulfilled, dependenciesFulfilled = null, a()));
}
function abort(a) {
  if (Module.onAbort) {
    Module.onAbort(a);
  }
  a = "Aborted(" + a + ")";
  err(a);
  ABORT = !0;
  EXITSTATUS = 1;
  throw new WebAssembly.RuntimeError(a + ". Build with -sASSERTIONS for more info.");
}
var dataURIPrefix = "data:application/octet-stream;base64,", isDataURI = function(a) {
  return a.startsWith(dataURIPrefix);
}, isFileURI = function(a) {
  return a.startsWith("file://");
}, wasmBinaryFile;
wasmBinaryFile = "craftsprint.wasm";
isDataURI(wasmBinaryFile) || (wasmBinaryFile = locateFile(wasmBinaryFile));
function getBinarySync(a) {
  if (a == wasmBinaryFile && wasmBinary) {
    return new Uint8Array(wasmBinary);
  }
  if (readBinary) {
    return readBinary(a);
  }
  throw "both async and sync fetching of the wasm failed";
}
function getBinaryPromise(a) {
  if (!wasmBinary && (ENVIRONMENT_IS_WEB || ENVIRONMENT_IS_WORKER)) {
    if ("function" == typeof fetch && !isFileURI(a)) {
      return fetch(a, {credentials:"same-origin"}).then(function(b) {
        if (!b.ok) {
          throw "failed to load wasm binary file at '" + a + "'";
        }
        return b.arrayBuffer();
      }).catch(function() {
        return getBinarySync(a);
      });
    }
    if (readAsync) {
      return new Promise(function(b, c) {
        readAsync(a, function(d) {
          return b(new Uint8Array(d));
        }, c);
      });
    }
  }
  return Promise.resolve().then(function() {
    return getBinarySync(a);
  });
}
function instantiateArrayBuffer(a, b, c) {
  return getBinaryPromise(a).then(function(d) {
    return WebAssembly.instantiate(d, b);
  }).then(function(d) {
    return d;
  }).then(c, function(d) {
    err("failed to asynchronously prepare wasm: " + d);
    abort(d);
  });
}
function instantiateAsync(a, b, c, d) {
  return a || "function" != typeof WebAssembly.instantiateStreaming || isDataURI(b) || isFileURI(b) || ENVIRONMENT_IS_NODE || "function" != typeof fetch ? instantiateArrayBuffer(b, c, d) : fetch(b, {credentials:"same-origin"}).then(function(e) {
    return WebAssembly.instantiateStreaming(e, c).then(d, function(g) {
      err("wasm streaming compile failed: " + g);
      err("falling back to ArrayBuffer instantiation");
      return instantiateArrayBuffer(b, c, d);
    });
  });
}
function createWasm() {
  function a(c, d) {
    wasmExports = c.exports;
    wasmMemory = wasmExports.ka;
    updateMemoryViews();
    wasmTable = wasmExports.ma;
    addOnInit(wasmExports.la);
    removeRunDependency("wasm-instantiate");
    return wasmExports;
  }
  var b = {a:wasmImports};
  addRunDependency("wasm-instantiate");
  if (Module.instantiateWasm) {
    try {
      return Module.instantiateWasm(b, a);
    } catch (c) {
      return err("Module.instantiateWasm callback failed with error: " + c), !1;
    }
  }
  instantiateAsync(wasmBinary, wasmBinaryFile, b, function(c) {
    a(c.instance);
  });
  return {};
}
var tempDouble, tempI64, ASM_CONSTS = {125896:function() {
  return document.hidden ? 1 : 0;
}, 125932:function() {
  return Math.max(1, window.innerWidth | 0);
}, 125979:function() {
  return Math.max(1, window.innerHeight | 0);
}, 126027:function() {
  return Math.min(Math.max(window.devicePixelRatio || 1, 1), 1.5);
}, 126100:function(a, b) {
  var c = document.getElementById("canvas");
  c && (c.style.position = "fixed", c.style.top = "0", c.style.left = "0", c.style.display = "block", c.style.width = a + "px", c.style.height = b + "px");
}, 126312:function() {
  return document.hidden ? 1 : 0;
}, 126348:function(a, b, c, d, e) {
  "function" === typeof updateUI && updateUI(a, b, c, d, e);
}};
function ExitStatus(a) {
  this.name = "ExitStatus";
  this.message = "Program terminated with exit(" + a + ")";
  this.status = a;
}
var callRuntimeCallbacks = function(a) {
  for (; 0 < a.length;) {
    a.shift()(Module);
  }
}, noExitRuntime = Module.noExitRuntime || !0, setErrNo = function(a) {
  return HEAP32[___errno_location() >> 2] = a;
}, PATH = {isAbs:function(a) {
  return "/" === a.charAt(0);
}, splitPath:function(a) {
  return /^(\/?|)([\s\S]*?)((?:\.{1,2}|[^\/]+?|)(\.[^.\/]*|))(?:[\/]*)$/.exec(a).slice(1);
}, normalizeArray:function(a, b) {
  for (var c = 0, d = a.length - 1; 0 <= d; d--) {
    var e = a[d];
    "." === e ? a.splice(d, 1) : ".." === e ? (a.splice(d, 1), c++) : c && (a.splice(d, 1), c--);
  }
  if (b) {
    for (; c; c--) {
      a.unshift("..");
    }
  }
  return a;
}, normalize:function(a) {
  var b = PATH.isAbs(a), c = "/" === a.substr(-1);
  (a = PATH.normalizeArray(a.split("/").filter(function(d) {
    return !!d;
  }), !b).join("/")) || b || (a = ".");
  a && c && (a += "/");
  return (b ? "/" : "") + a;
}, dirname:function(a) {
  var b = PATH.splitPath(a);
  a = b[0];
  b = b[1];
  if (!a && !b) {
    return ".";
  }
  b && (b = b.substr(0, b.length - 1));
  return a + b;
}, basename:function(a) {
  if ("/" === a) {
    return "/";
  }
  a = PATH.normalize(a);
  a = a.replace(/\/$/, "");
  var b = a.lastIndexOf("/");
  return -1 === b ? a : a.substr(b + 1);
}, join:function() {
  var a = Array.prototype.slice.call(arguments);
  return PATH.normalize(a.join("/"));
}, join2:function(a, b) {
  return PATH.normalize(a + "/" + b);
}}, initRandomFill = function() {
  if ("object" == typeof crypto && "function" == typeof crypto.getRandomValues) {
    return function(c) {
      return crypto.getRandomValues(c);
    };
  }
  if (ENVIRONMENT_IS_NODE) {
    try {
      var a = require("crypto");
      if (a.randomFillSync) {
        return function(c) {
          return a.randomFillSync(c);
        };
      }
      var b = a.randomBytes;
      return function(c) {
        return c.set(b(c.byteLength)), c;
      };
    } catch (c) {
    }
  }
  abort("initRandomDevice");
}, randomFill = function(a) {
  return (randomFill = initRandomFill())(a);
}, PATH_FS = {resolve:function() {
  for (var a = "", b = !1, c = arguments.length - 1; -1 <= c && !b; c--) {
    b = 0 <= c ? arguments[c] : FS.cwd();
    if ("string" != typeof b) {
      throw new TypeError("Arguments to path.resolve must be strings");
    }
    if (!b) {
      return "";
    }
    a = b + "/" + a;
    b = PATH.isAbs(b);
  }
  a = PATH.normalizeArray(a.split("/").filter(function(d) {
    return !!d;
  }), !b).join("/");
  return (b ? "/" : "") + a || ".";
}, relative:function(a, b) {
  function c(f) {
    for (var h = 0; h < f.length && "" === f[h]; h++) {
    }
    for (var k = f.length - 1; 0 <= k && "" === f[k]; k--) {
    }
    return h > k ? [] : f.slice(h, k - h + 1);
  }
  a = PATH_FS.resolve(a).substr(1);
  b = PATH_FS.resolve(b).substr(1);
  a = c(a.split("/"));
  b = c(b.split("/"));
  for (var d = Math.min(a.length, b.length), e = d, g = 0; g < d; g++) {
    if (a[g] !== b[g]) {
      e = g;
      break;
    }
  }
  d = [];
  for (g = e; g < a.length; g++) {
    d.push("..");
  }
  d = d.concat(b.slice(e));
  return d.join("/");
}}, UTF8Decoder = "undefined" != typeof TextDecoder ? new TextDecoder("utf8") : void 0, UTF8ArrayToString = function(a, b, c) {
  var d = b + c;
  for (c = b; a[c] && !(c >= d);) {
    ++c;
  }
  if (16 < c - b && a.buffer && UTF8Decoder) {
    return UTF8Decoder.decode(a.subarray(b, c));
  }
  for (d = ""; b < c;) {
    var e = a[b++];
    if (e & 128) {
      var g = a[b++] & 63;
      if (192 == (e & 224)) {
        d += String.fromCharCode((e & 31) << 6 | g);
      } else {
        var f = a[b++] & 63;
        e = 224 == (e & 240) ? (e & 15) << 12 | g << 6 | f : (e & 7) << 18 | g << 12 | f << 6 | a[b++] & 63;
        65536 > e ? d += String.fromCharCode(e) : (e -= 65536, d += String.fromCharCode(55296 | e >> 10, 56320 | e & 1023));
      }
    } else {
      d += String.fromCharCode(e);
    }
  }
  return d;
}, FS_stdin_getChar_buffer = [], lengthBytesUTF8 = function(a) {
  for (var b = 0, c = 0; c < a.length; ++c) {
    var d = a.charCodeAt(c);
    127 >= d ? b++ : 2047 >= d ? b += 2 : 55296 <= d && 57343 >= d ? (b += 4, ++c) : b += 3;
  }
  return b;
}, stringToUTF8Array = function(a, b, c, d) {
  if (!(0 < d)) {
    return 0;
  }
  var e = c;
  d = c + d - 1;
  for (var g = 0; g < a.length; ++g) {
    var f = a.charCodeAt(g);
    if (55296 <= f && 57343 >= f) {
      var h = a.charCodeAt(++g);
      f = 65536 + ((f & 1023) << 10) | h & 1023;
    }
    if (127 >= f) {
      if (c >= d) {
        break;
      }
      b[c++] = f;
    } else {
      if (2047 >= f) {
        if (c + 1 >= d) {
          break;
        }
        b[c++] = 192 | f >> 6;
      } else {
        if (65535 >= f) {
          if (c + 2 >= d) {
            break;
          }
          b[c++] = 224 | f >> 12;
        } else {
          if (c + 3 >= d) {
            break;
          }
          b[c++] = 240 | f >> 18;
          b[c++] = 128 | f >> 12 & 63;
        }
        b[c++] = 128 | f >> 6 & 63;
      }
      b[c++] = 128 | f & 63;
    }
  }
  b[c] = 0;
  return c - e;
};
function intArrayFromString(a, b, c) {
  c = 0 < c ? c : lengthBytesUTF8(a) + 1;
  c = Array(c);
  a = stringToUTF8Array(a, c, 0, c.length);
  b && (c.length = a);
  return c;
}
var FS_stdin_getChar = function() {
  if (!FS_stdin_getChar_buffer.length) {
    var a = null;
    if (ENVIRONMENT_IS_NODE) {
      a = Buffer.alloc(256);
      var b = 0, c = process.stdin.fd;
      try {
        b = fs.readSync(c, a);
      } catch (d) {
        if (d.toString().includes("EOF")) {
          b = 0;
        } else {
          throw d;
        }
      }
      a = 0 < b ? a.slice(0, b).toString("utf-8") : null;
    } else {
      "undefined" != typeof window && "function" == typeof window.prompt ? (a = window.prompt("Input: "), null !== a && (a += "\n")) : "function" == typeof readline && (a = readline(), null !== a && (a += "\n"));
    }
    if (!a) {
      return null;
    }
    FS_stdin_getChar_buffer = intArrayFromString(a, !0);
  }
  return FS_stdin_getChar_buffer.shift();
}, TTY = {ttys:[], init:function() {
}, shutdown:function() {
}, register:function(a, b) {
  TTY.ttys[a] = {input:[], output:[], ops:b};
  FS.registerDevice(a, TTY.stream_ops);
}, stream_ops:{open:function(a) {
  var b = TTY.ttys[a.node.rdev];
  if (!b) {
    throw new FS.ErrnoError(43);
  }
  a.tty = b;
  a.seekable = !1;
}, close:function(a) {
  a.tty.ops.fsync(a.tty);
}, fsync:function(a) {
  a.tty.ops.fsync(a.tty);
}, read:function(a, b, c, d, e) {
  if (!a.tty || !a.tty.ops.get_char) {
    throw new FS.ErrnoError(60);
  }
  for (var g = e = 0; g < d; g++) {
    try {
      var f = a.tty.ops.get_char(a.tty);
    } catch (h) {
      throw new FS.ErrnoError(29);
    }
    if (void 0 === f && 0 === e) {
      throw new FS.ErrnoError(6);
    }
    if (null === f || void 0 === f) {
      break;
    }
    e++;
    b[c + g] = f;
  }
  e && (a.node.timestamp = Date.now());
  return e;
}, write:function(a, b, c, d, e) {
  if (!a.tty || !a.tty.ops.put_char) {
    throw new FS.ErrnoError(60);
  }
  try {
    for (e = 0; e < d; e++) {
      a.tty.ops.put_char(a.tty, b[c + e]);
    }
  } catch (g) {
    throw new FS.ErrnoError(29);
  }
  d && (a.node.timestamp = Date.now());
  return e;
}}, default_tty_ops:{get_char:function(a) {
  return FS_stdin_getChar();
}, put_char:function(a, b) {
  null === b || 10 === b ? (out(UTF8ArrayToString(a.output, 0)), a.output = []) : 0 != b && a.output.push(b);
}, fsync:function(a) {
  a.output && 0 < a.output.length && (out(UTF8ArrayToString(a.output, 0)), a.output = []);
}, ioctl_tcgets:function(a) {
  return {c_iflag:25856, c_oflag:5, c_cflag:191, c_lflag:35387, c_cc:[3, 28, 127, 21, 4, 0, 1, 0, 17, 19, 26, 0, 18, 15, 23, 22, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0]};
}, ioctl_tcsets:function(a, b, c) {
  return 0;
}, ioctl_tiocgwinsz:function(a) {
  return [24, 80];
}}, default_tty1_ops:{put_char:function(a, b) {
  null === b || 10 === b ? (err(UTF8ArrayToString(a.output, 0)), a.output = []) : 0 != b && a.output.push(b);
}, fsync:function(a) {
  a.output && 0 < a.output.length && (err(UTF8ArrayToString(a.output, 0)), a.output = []);
}}}, mmapAlloc = function(a) {
  abort();
}, MEMFS = {ops_table:null, mount:function(a) {
  return MEMFS.createNode(null, "/", 16895, 0);
}, createNode:function(a, b, c, d) {
  if (FS.isBlkdev(c) || FS.isFIFO(c)) {
    throw new FS.ErrnoError(63);
  }
  MEMFS.ops_table || (MEMFS.ops_table = {dir:{node:{getattr:MEMFS.node_ops.getattr, setattr:MEMFS.node_ops.setattr, lookup:MEMFS.node_ops.lookup, mknod:MEMFS.node_ops.mknod, rename:MEMFS.node_ops.rename, unlink:MEMFS.node_ops.unlink, rmdir:MEMFS.node_ops.rmdir, readdir:MEMFS.node_ops.readdir, symlink:MEMFS.node_ops.symlink}, stream:{llseek:MEMFS.stream_ops.llseek}}, file:{node:{getattr:MEMFS.node_ops.getattr, setattr:MEMFS.node_ops.setattr}, stream:{llseek:MEMFS.stream_ops.llseek, read:MEMFS.stream_ops.read, 
  write:MEMFS.stream_ops.write, allocate:MEMFS.stream_ops.allocate, mmap:MEMFS.stream_ops.mmap, msync:MEMFS.stream_ops.msync}}, link:{node:{getattr:MEMFS.node_ops.getattr, setattr:MEMFS.node_ops.setattr, readlink:MEMFS.node_ops.readlink}, stream:{}}, chrdev:{node:{getattr:MEMFS.node_ops.getattr, setattr:MEMFS.node_ops.setattr}, stream:FS.chrdev_stream_ops}});
  c = FS.createNode(a, b, c, d);
  FS.isDir(c.mode) ? (c.node_ops = MEMFS.ops_table.dir.node, c.stream_ops = MEMFS.ops_table.dir.stream, c.contents = {}) : FS.isFile(c.mode) ? (c.node_ops = MEMFS.ops_table.file.node, c.stream_ops = MEMFS.ops_table.file.stream, c.usedBytes = 0, c.contents = null) : FS.isLink(c.mode) ? (c.node_ops = MEMFS.ops_table.link.node, c.stream_ops = MEMFS.ops_table.link.stream) : FS.isChrdev(c.mode) && (c.node_ops = MEMFS.ops_table.chrdev.node, c.stream_ops = MEMFS.ops_table.chrdev.stream);
  c.timestamp = Date.now();
  a && (a.contents[b] = c, a.timestamp = c.timestamp);
  return c;
}, getFileDataAsTypedArray:function(a) {
  return a.contents ? a.contents.subarray ? a.contents.subarray(0, a.usedBytes) : new Uint8Array(a.contents) : new Uint8Array(0);
}, expandFileStorage:function(a, b) {
  var c = a.contents ? a.contents.length : 0;
  c >= b || (b = Math.max(b, c * (1048576 > c ? 2 : 1.125) >>> 0), 0 != c && (b = Math.max(b, 256)), c = a.contents, a.contents = new Uint8Array(b), 0 < a.usedBytes && a.contents.set(c.subarray(0, a.usedBytes), 0));
}, resizeFileStorage:function(a, b) {
  if (a.usedBytes != b) {
    if (0 == b) {
      a.contents = null, a.usedBytes = 0;
    } else {
      var c = a.contents;
      a.contents = new Uint8Array(b);
      c && a.contents.set(c.subarray(0, Math.min(b, a.usedBytes)));
      a.usedBytes = b;
    }
  }
}, node_ops:{getattr:function(a) {
  var b = {};
  b.dev = FS.isChrdev(a.mode) ? a.id : 1;
  b.ino = a.id;
  b.mode = a.mode;
  b.nlink = 1;
  b.uid = 0;
  b.gid = 0;
  b.rdev = a.rdev;
  FS.isDir(a.mode) ? b.size = 4096 : FS.isFile(a.mode) ? b.size = a.usedBytes : FS.isLink(a.mode) ? b.size = a.link.length : b.size = 0;
  b.atime = new Date(a.timestamp);
  b.mtime = new Date(a.timestamp);
  b.ctime = new Date(a.timestamp);
  b.blksize = 4096;
  b.blocks = Math.ceil(b.size / b.blksize);
  return b;
}, setattr:function(a, b) {
  void 0 !== b.mode && (a.mode = b.mode);
  void 0 !== b.timestamp && (a.timestamp = b.timestamp);
  void 0 !== b.size && MEMFS.resizeFileStorage(a, b.size);
}, lookup:function(a, b) {
  throw FS.genericErrors[44];
}, mknod:function(a, b, c, d) {
  return MEMFS.createNode(a, b, c, d);
}, rename:function(a, b, c) {
  if (FS.isDir(a.mode)) {
    try {
      var d = FS.lookupNode(b, c);
    } catch (g) {
    }
    if (d) {
      for (var e in d.contents) {
        throw new FS.ErrnoError(55);
      }
    }
  }
  delete a.parent.contents[a.name];
  a.parent.timestamp = Date.now();
  a.name = c;
  b.contents[c] = a;
  b.timestamp = a.parent.timestamp;
  a.parent = b;
}, unlink:function(a, b) {
  delete a.contents[b];
  a.timestamp = Date.now();
}, rmdir:function(a, b) {
  var c = FS.lookupNode(a, b), d;
  for (d in c.contents) {
    throw new FS.ErrnoError(55);
  }
  delete a.contents[b];
  a.timestamp = Date.now();
}, readdir:function(a) {
  var b = [".", ".."], c;
  for (c in a.contents) {
    a.contents.hasOwnProperty(c) && b.push(c);
  }
  return b;
}, symlink:function(a, b, c) {
  a = MEMFS.createNode(a, b, 41471, 0);
  a.link = c;
  return a;
}, readlink:function(a) {
  if (!FS.isLink(a.mode)) {
    throw new FS.ErrnoError(28);
  }
  return a.link;
}}, stream_ops:{read:function(a, b, c, d, e) {
  var g = a.node.contents;
  if (e >= a.node.usedBytes) {
    return 0;
  }
  a = Math.min(a.node.usedBytes - e, d);
  if (8 < a && g.subarray) {
    b.set(g.subarray(e, e + a), c);
  } else {
    for (d = 0; d < a; d++) {
      b[c + d] = g[e + d];
    }
  }
  return a;
}, write:function(a, b, c, d, e, g) {
  b.buffer === HEAP8.buffer && (g = !1);
  if (!d) {
    return 0;
  }
  a = a.node;
  a.timestamp = Date.now();
  if (b.subarray && (!a.contents || a.contents.subarray)) {
    if (g) {
      return a.contents = b.subarray(c, c + d), a.usedBytes = d;
    }
    if (0 === a.usedBytes && 0 === e) {
      return a.contents = b.slice(c, c + d), a.usedBytes = d;
    }
    if (e + d <= a.usedBytes) {
      return a.contents.set(b.subarray(c, c + d), e), d;
    }
  }
  MEMFS.expandFileStorage(a, e + d);
  if (a.contents.subarray && b.subarray) {
    a.contents.set(b.subarray(c, c + d), e);
  } else {
    for (g = 0; g < d; g++) {
      a.contents[e + g] = b[c + g];
    }
  }
  a.usedBytes = Math.max(a.usedBytes, e + d);
  return d;
}, llseek:function(a, b, c) {
  1 === c ? b += a.position : 2 === c && FS.isFile(a.node.mode) && (b += a.node.usedBytes);
  if (0 > b) {
    throw new FS.ErrnoError(28);
  }
  return b;
}, allocate:function(a, b, c) {
  MEMFS.expandFileStorage(a.node, b + c);
  a.node.usedBytes = Math.max(a.node.usedBytes, b + c);
}, mmap:function(a, b, c, d, e) {
  if (!FS.isFile(a.node.mode)) {
    throw new FS.ErrnoError(43);
  }
  a = a.node.contents;
  if (e & 2 || a.buffer !== HEAP8.buffer) {
    if (0 < c || c + b < a.length) {
      a = a.subarray ? a.subarray(c, c + b) : Array.prototype.slice.call(a, c, c + b);
    }
    c = !0;
    b = mmapAlloc(b);
    if (!b) {
      throw new FS.ErrnoError(48);
    }
    HEAP8.set(a, b);
  } else {
    c = !1, b = a.byteOffset;
  }
  return {ptr:b, allocated:c};
}, msync:function(a, b, c, d, e) {
  MEMFS.stream_ops.write(a, b, 0, d, c, !1);
  return 0;
}}}, asyncLoad = function(a, b, c, d) {
  var e = d ? "" : getUniqueRunDependency("al " + a);
  readAsync(a, function(g) {
    assert(g, 'Loading data file "' + a + '" failed (no arrayBuffer).');
    b(new Uint8Array(g));
    e && removeRunDependency(e);
  }, function(g) {
    if (c) {
      c();
    } else {
      throw 'Loading data file "' + a + '" failed.';
    }
  });
  e && addRunDependency(e);
}, FS_createDataFile = function(a, b, c, d, e, g) {
  FS.createDataFile(a, b, c, d, e, g);
}, preloadPlugins = Module.preloadPlugins || [], FS_handledByPreloadPlugin = function(a, b, c, d) {
  "undefined" != typeof Browser && Browser.init();
  var e = !1;
  preloadPlugins.forEach(function(g) {
    !e && g.canHandle(b) && (g.handle(a, b, c, d), e = !0);
  });
  return e;
}, FS_createPreloadedFile = function(a, b, c, d, e, g, f, h, k, l) {
  function m(q) {
    function r(t) {
      l && l();
      h || FS_createDataFile(a, b, t, d, e, k);
      g && g();
      removeRunDependency(p);
    }
    FS_handledByPreloadPlugin(q, n, r, function() {
      f && f();
      removeRunDependency(p);
    }) || r(q);
  }
  var n = b ? PATH_FS.resolve(PATH.join2(a, b)) : a, p = getUniqueRunDependency("cp " + n);
  addRunDependency(p);
  "string" == typeof c ? asyncLoad(c, function(q) {
    return m(q);
  }, f) : m(c);
}, FS_modeStringToFlags = function(a) {
  var b = {r:0, "r+":2, w:577, "w+":578, a:1089, "a+":1090}[a];
  if ("undefined" == typeof b) {
    throw Error("Unknown file open mode: " + a);
  }
  return b;
}, FS_getMode = function(a, b) {
  var c = 0;
  a && (c |= 365);
  b && (c |= 146);
  return c;
}, FS = {root:null, mounts:[], devices:{}, streams:[], nextInode:1, nameTable:null, currentPath:"/", initialized:!1, ignorePermissions:!0, ErrnoError:null, genericErrors:{}, filesystems:null, syncFSRequests:0, lookupPath:function(a, b) {
  b = void 0 === b ? {} : b;
  a = PATH_FS.resolve(a);
  if (!a) {
    return {path:"", node:null};
  }
  b = Object.assign({follow_mount:!0, recurse_count:0}, b);
  if (8 < b.recurse_count) {
    throw new FS.ErrnoError(32);
  }
  a = a.split("/").filter(function(f) {
    return !!f;
  });
  for (var c = FS.root, d = "/", e = 0; e < a.length; e++) {
    var g = e === a.length - 1;
    if (g && b.parent) {
      break;
    }
    c = FS.lookupNode(c, a[e]);
    d = PATH.join2(d, a[e]);
    FS.isMountpoint(c) && (!g || g && b.follow_mount) && (c = c.mounted.root);
    if (!g || b.follow) {
      for (g = 0; FS.isLink(c.mode);) {
        if (c = FS.readlink(d), d = PATH_FS.resolve(PATH.dirname(d), c), c = FS.lookupPath(d, {recurse_count:b.recurse_count + 1}).node, 40 < g++) {
          throw new FS.ErrnoError(32);
        }
      }
    }
  }
  return {path:d, node:c};
}, getPath:function(a) {
  for (var b;;) {
    if (FS.isRoot(a)) {
      return a = a.mount.mountpoint, b ? "/" !== a[a.length - 1] ? a + "/" + b : a + b : a;
    }
    b = b ? a.name + "/" + b : a.name;
    a = a.parent;
  }
}, hashName:function(a, b) {
  for (var c = 0, d = 0; d < b.length; d++) {
    c = (c << 5) - c + b.charCodeAt(d) | 0;
  }
  return (a + c >>> 0) % FS.nameTable.length;
}, hashAddNode:function(a) {
  var b = FS.hashName(a.parent.id, a.name);
  a.name_next = FS.nameTable[b];
  FS.nameTable[b] = a;
}, hashRemoveNode:function(a) {
  var b = FS.hashName(a.parent.id, a.name);
  if (FS.nameTable[b] === a) {
    FS.nameTable[b] = a.name_next;
  } else {
    for (b = FS.nameTable[b]; b;) {
      if (b.name_next === a) {
        b.name_next = a.name_next;
        break;
      }
      b = b.name_next;
    }
  }
}, lookupNode:function(a, b) {
  var c = FS.mayLookup(a);
  if (c) {
    throw new FS.ErrnoError(c, a);
  }
  c = FS.hashName(a.id, b);
  for (c = FS.nameTable[c]; c; c = c.name_next) {
    var d = c.name;
    if (c.parent.id === a.id && d === b) {
      return c;
    }
  }
  return FS.lookup(a, b);
}, createNode:function(a, b, c, d) {
  a = new FS.FSNode(a, b, c, d);
  FS.hashAddNode(a);
  return a;
}, destroyNode:function(a) {
  FS.hashRemoveNode(a);
}, isRoot:function(a) {
  return a === a.parent;
}, isMountpoint:function(a) {
  return !!a.mounted;
}, isFile:function(a) {
  return 32768 === (a & 61440);
}, isDir:function(a) {
  return 16384 === (a & 61440);
}, isLink:function(a) {
  return 40960 === (a & 61440);
}, isChrdev:function(a) {
  return 8192 === (a & 61440);
}, isBlkdev:function(a) {
  return 24576 === (a & 61440);
}, isFIFO:function(a) {
  return 4096 === (a & 61440);
}, isSocket:function(a) {
  return 49152 === (a & 49152);
}, flagsToPermissionString:function(a) {
  var b = ["r", "w", "rw"][a & 3];
  a & 512 && (b += "w");
  return b;
}, nodePermissions:function(a, b) {
  if (FS.ignorePermissions) {
    return 0;
  }
  if (!b.includes("r") || a.mode & 292) {
    if (b.includes("w") && !(a.mode & 146) || b.includes("x") && !(a.mode & 73)) {
      return 2;
    }
  } else {
    return 2;
  }
  return 0;
}, mayLookup:function(a) {
  var b = FS.nodePermissions(a, "x");
  return b ? b : a.node_ops.lookup ? 0 : 2;
}, mayCreate:function(a, b) {
  try {
    return FS.lookupNode(a, b), 20;
  } catch (c) {
  }
  return FS.nodePermissions(a, "wx");
}, mayDelete:function(a, b, c) {
  try {
    var d = FS.lookupNode(a, b);
  } catch (e) {
    return e.errno;
  }
  if (a = FS.nodePermissions(a, "wx")) {
    return a;
  }
  if (c) {
    if (!FS.isDir(d.mode)) {
      return 54;
    }
    if (FS.isRoot(d) || FS.getPath(d) === FS.cwd()) {
      return 10;
    }
  } else {
    if (FS.isDir(d.mode)) {
      return 31;
    }
  }
  return 0;
}, mayOpen:function(a, b) {
  return a ? FS.isLink(a.mode) ? 32 : FS.isDir(a.mode) && ("r" !== FS.flagsToPermissionString(b) || b & 512) ? 31 : FS.nodePermissions(a, FS.flagsToPermissionString(b)) : 44;
}, MAX_OPEN_FDS:4096, nextfd:function() {
  for (var a = 0; a <= FS.MAX_OPEN_FDS; a++) {
    if (!FS.streams[a]) {
      return a;
    }
  }
  throw new FS.ErrnoError(33);
}, getStreamChecked:function(a) {
  a = FS.getStream(a);
  if (!a) {
    throw new FS.ErrnoError(8);
  }
  return a;
}, getStream:function(a) {
  return FS.streams[a];
}, createStream:function(a, b) {
  b = void 0 === b ? -1 : b;
  FS.FSStream || (FS.FSStream = function() {
    this.shared = {};
  }, FS.FSStream.prototype = {}, Object.defineProperties(FS.FSStream.prototype, {object:{get:function() {
    return this.node;
  }, set:function(c) {
    this.node = c;
  }}, isRead:{get:function() {
    return 1 !== (this.flags & 2097155);
  }}, isWrite:{get:function() {
    return 0 !== (this.flags & 2097155);
  }}, isAppend:{get:function() {
    return this.flags & 1024;
  }}, flags:{get:function() {
    return this.shared.flags;
  }, set:function(c) {
    this.shared.flags = c;
  }}, position:{get:function() {
    return this.shared.position;
  }, set:function(c) {
    this.shared.position = c;
  }}}));
  a = Object.assign(new FS.FSStream(), a);
  -1 == b && (b = FS.nextfd());
  a.fd = b;
  return FS.streams[b] = a;
}, closeStream:function(a) {
  FS.streams[a] = null;
}, chrdev_stream_ops:{open:function(a) {
  var b = FS.getDevice(a.node.rdev);
  a.stream_ops = b.stream_ops;
  a.stream_ops.open && a.stream_ops.open(a);
}, llseek:function() {
  throw new FS.ErrnoError(70);
}}, major:function(a) {
  return a >> 8;
}, minor:function(a) {
  return a & 255;
}, makedev:function(a, b) {
  return a << 8 | b;
}, registerDevice:function(a, b) {
  FS.devices[a] = {stream_ops:b};
}, getDevice:function(a) {
  return FS.devices[a];
}, getMounts:function(a) {
  var b = [];
  for (a = [a]; a.length;) {
    var c = a.pop();
    b.push(c);
    a.push.apply(a, c.mounts);
  }
  return b;
}, syncfs:function(a, b) {
  function c(f) {
    FS.syncFSRequests--;
    return b(f);
  }
  function d(f) {
    if (f) {
      if (!d.errored) {
        return d.errored = !0, c(f);
      }
    } else {
      ++g >= e.length && c(null);
    }
  }
  "function" == typeof a && (b = a, a = !1);
  FS.syncFSRequests++;
  1 < FS.syncFSRequests && err("warning: " + FS.syncFSRequests + " FS.syncfs operations in flight at once, probably just doing extra work");
  var e = FS.getMounts(FS.root.mount), g = 0;
  e.forEach(function(f) {
    if (!f.type.syncfs) {
      return d(null);
    }
    f.type.syncfs(f, a, d);
  });
}, mount:function(a, b, c) {
  var d = "/" === c, e = !c;
  if (d && FS.root) {
    throw new FS.ErrnoError(10);
  }
  if (!d && !e) {
    var g = FS.lookupPath(c, {follow_mount:!1});
    c = g.path;
    g = g.node;
    if (FS.isMountpoint(g)) {
      throw new FS.ErrnoError(10);
    }
    if (!FS.isDir(g.mode)) {
      throw new FS.ErrnoError(54);
    }
  }
  b = {type:a, opts:b, mountpoint:c, mounts:[]};
  a = a.mount(b);
  a.mount = b;
  b.root = a;
  d ? FS.root = a : g && (g.mounted = b, g.mount && g.mount.mounts.push(b));
  return a;
}, unmount:function(a) {
  a = FS.lookupPath(a, {follow_mount:!1});
  if (!FS.isMountpoint(a.node)) {
    throw new FS.ErrnoError(28);
  }
  a = a.node;
  var b = a.mounted, c = FS.getMounts(b);
  Object.keys(FS.nameTable).forEach(function(d) {
    for (d = FS.nameTable[d]; d;) {
      var e = d.name_next;
      c.includes(d.mount) && FS.destroyNode(d);
      d = e;
    }
  });
  a.mounted = null;
  b = a.mount.mounts.indexOf(b);
  a.mount.mounts.splice(b, 1);
}, lookup:function(a, b) {
  return a.node_ops.lookup(a, b);
}, mknod:function(a, b, c) {
  var d = FS.lookupPath(a, {parent:!0}).node;
  a = PATH.basename(a);
  if (!a || "." === a || ".." === a) {
    throw new FS.ErrnoError(28);
  }
  var e = FS.mayCreate(d, a);
  if (e) {
    throw new FS.ErrnoError(e);
  }
  if (!d.node_ops.mknod) {
    throw new FS.ErrnoError(63);
  }
  return d.node_ops.mknod(d, a, b, c);
}, create:function(a, b) {
  return FS.mknod(a, (void 0 !== b ? b : 438) & 4095 | 32768, 0);
}, mkdir:function(a, b) {
  return FS.mknod(a, (void 0 !== b ? b : 511) & 1023 | 16384, 0);
}, mkdirTree:function(a, b) {
  a = a.split("/");
  for (var c = "", d = 0; d < a.length; ++d) {
    if (a[d]) {
      c += "/" + a[d];
      try {
        FS.mkdir(c, b);
      } catch (e) {
        if (20 != e.errno) {
          throw e;
        }
      }
    }
  }
}, mkdev:function(a, b, c) {
  "undefined" == typeof c && (c = b, b = 438);
  return FS.mknod(a, b | 8192, c);
}, symlink:function(a, b) {
  if (!PATH_FS.resolve(a)) {
    throw new FS.ErrnoError(44);
  }
  var c = FS.lookupPath(b, {parent:!0}).node;
  if (!c) {
    throw new FS.ErrnoError(44);
  }
  b = PATH.basename(b);
  var d = FS.mayCreate(c, b);
  if (d) {
    throw new FS.ErrnoError(d);
  }
  if (!c.node_ops.symlink) {
    throw new FS.ErrnoError(63);
  }
  return c.node_ops.symlink(c, b, a);
}, rename:function(a, b) {
  var c = PATH.dirname(a), d = PATH.dirname(b), e = PATH.basename(a), g = PATH.basename(b);
  var f = FS.lookupPath(a, {parent:!0});
  var h = f.node;
  f = FS.lookupPath(b, {parent:!0});
  f = f.node;
  if (!h || !f) {
    throw new FS.ErrnoError(44);
  }
  if (h.mount !== f.mount) {
    throw new FS.ErrnoError(75);
  }
  var k = FS.lookupNode(h, e);
  a = PATH_FS.relative(a, d);
  if ("." !== a.charAt(0)) {
    throw new FS.ErrnoError(28);
  }
  a = PATH_FS.relative(b, c);
  if ("." !== a.charAt(0)) {
    throw new FS.ErrnoError(55);
  }
  try {
    var l = FS.lookupNode(f, g);
  } catch (m) {
  }
  if (k !== l) {
    b = FS.isDir(k.mode);
    if (e = FS.mayDelete(h, e, b)) {
      throw new FS.ErrnoError(e);
    }
    if (e = l ? FS.mayDelete(f, g, b) : FS.mayCreate(f, g)) {
      throw new FS.ErrnoError(e);
    }
    if (!h.node_ops.rename) {
      throw new FS.ErrnoError(63);
    }
    if (FS.isMountpoint(k) || l && FS.isMountpoint(l)) {
      throw new FS.ErrnoError(10);
    }
    if (f !== h && (e = FS.nodePermissions(h, "w"))) {
      throw new FS.ErrnoError(e);
    }
    FS.hashRemoveNode(k);
    try {
      h.node_ops.rename(k, f, g);
    } catch (m) {
      throw m;
    } finally {
      FS.hashAddNode(k);
    }
  }
}, rmdir:function(a) {
  var b = FS.lookupPath(a, {parent:!0}).node;
  a = PATH.basename(a);
  var c = FS.lookupNode(b, a), d = FS.mayDelete(b, a, !0);
  if (d) {
    throw new FS.ErrnoError(d);
  }
  if (!b.node_ops.rmdir) {
    throw new FS.ErrnoError(63);
  }
  if (FS.isMountpoint(c)) {
    throw new FS.ErrnoError(10);
  }
  b.node_ops.rmdir(b, a);
  FS.destroyNode(c);
}, readdir:function(a) {
  a = FS.lookupPath(a, {follow:!0}).node;
  if (!a.node_ops.readdir) {
    throw new FS.ErrnoError(54);
  }
  return a.node_ops.readdir(a);
}, unlink:function(a) {
  var b = FS.lookupPath(a, {parent:!0}).node;
  if (!b) {
    throw new FS.ErrnoError(44);
  }
  a = PATH.basename(a);
  var c = FS.lookupNode(b, a), d = FS.mayDelete(b, a, !1);
  if (d) {
    throw new FS.ErrnoError(d);
  }
  if (!b.node_ops.unlink) {
    throw new FS.ErrnoError(63);
  }
  if (FS.isMountpoint(c)) {
    throw new FS.ErrnoError(10);
  }
  b.node_ops.unlink(b, a);
  FS.destroyNode(c);
}, readlink:function(a) {
  a = FS.lookupPath(a).node;
  if (!a) {
    throw new FS.ErrnoError(44);
  }
  if (!a.node_ops.readlink) {
    throw new FS.ErrnoError(28);
  }
  return PATH_FS.resolve(FS.getPath(a.parent), a.node_ops.readlink(a));
}, stat:function(a, b) {
  a = FS.lookupPath(a, {follow:!b}).node;
  if (!a) {
    throw new FS.ErrnoError(44);
  }
  if (!a.node_ops.getattr) {
    throw new FS.ErrnoError(63);
  }
  return a.node_ops.getattr(a);
}, lstat:function(a) {
  return FS.stat(a, !0);
}, chmod:function(a, b, c) {
  a = "string" == typeof a ? FS.lookupPath(a, {follow:!c}).node : a;
  if (!a.node_ops.setattr) {
    throw new FS.ErrnoError(63);
  }
  a.node_ops.setattr(a, {mode:b & 4095 | a.mode & -4096, timestamp:Date.now()});
}, lchmod:function(a, b) {
  FS.chmod(a, b, !0);
}, fchmod:function(a, b) {
  a = FS.getStreamChecked(a);
  FS.chmod(a.node, b);
}, chown:function(a, b, c, d) {
  a = "string" == typeof a ? FS.lookupPath(a, {follow:!d}).node : a;
  if (!a.node_ops.setattr) {
    throw new FS.ErrnoError(63);
  }
  a.node_ops.setattr(a, {timestamp:Date.now()});
}, lchown:function(a, b, c) {
  FS.chown(a, b, c, !0);
}, fchown:function(a, b, c) {
  a = FS.getStreamChecked(a);
  FS.chown(a.node, b, c);
}, truncate:function(a, b) {
  if (0 > b) {
    throw new FS.ErrnoError(28);
  }
  a = "string" == typeof a ? FS.lookupPath(a, {follow:!0}).node : a;
  if (!a.node_ops.setattr) {
    throw new FS.ErrnoError(63);
  }
  if (FS.isDir(a.mode)) {
    throw new FS.ErrnoError(31);
  }
  if (!FS.isFile(a.mode)) {
    throw new FS.ErrnoError(28);
  }
  var c = FS.nodePermissions(a, "w");
  if (c) {
    throw new FS.ErrnoError(c);
  }
  a.node_ops.setattr(a, {size:b, timestamp:Date.now()});
}, ftruncate:function(a, b) {
  a = FS.getStreamChecked(a);
  if (0 === (a.flags & 2097155)) {
    throw new FS.ErrnoError(28);
  }
  FS.truncate(a.node, b);
}, utime:function(a, b, c) {
  a = FS.lookupPath(a, {follow:!0}).node;
  a.node_ops.setattr(a, {timestamp:Math.max(b, c)});
}, open:function(a, b, c) {
  if ("" === a) {
    throw new FS.ErrnoError(44);
  }
  b = "string" == typeof b ? FS_modeStringToFlags(b) : b;
  c = b & 64 ? ("undefined" == typeof c ? 438 : c) & 4095 | 32768 : 0;
  if ("object" == typeof a) {
    var d = a;
  } else {
    a = PATH.normalize(a);
    try {
      d = FS.lookupPath(a, {follow:!(b & 131072)}).node;
    } catch (g) {
    }
  }
  var e = !1;
  if (b & 64) {
    if (d) {
      if (b & 128) {
        throw new FS.ErrnoError(20);
      }
    } else {
      d = FS.mknod(a, c, 0), e = !0;
    }
  }
  if (!d) {
    throw new FS.ErrnoError(44);
  }
  FS.isChrdev(d.mode) && (b &= -513);
  if (b & 65536 && !FS.isDir(d.mode)) {
    throw new FS.ErrnoError(54);
  }
  if (!e && (c = FS.mayOpen(d, b))) {
    throw new FS.ErrnoError(c);
  }
  b & 512 && !e && FS.truncate(d, 0);
  b &= -131713;
  d = FS.createStream({node:d, path:FS.getPath(d), flags:b, seekable:!0, position:0, stream_ops:d.stream_ops, ungotten:[], error:!1});
  d.stream_ops.open && d.stream_ops.open(d);
  !Module.logReadFiles || b & 1 || (FS.readFiles || (FS.readFiles = {}), a in FS.readFiles || (FS.readFiles[a] = 1));
  return d;
}, close:function(a) {
  if (FS.isClosed(a)) {
    throw new FS.ErrnoError(8);
  }
  a.getdents && (a.getdents = null);
  try {
    a.stream_ops.close && a.stream_ops.close(a);
  } catch (b) {
    throw b;
  } finally {
    FS.closeStream(a.fd);
  }
  a.fd = null;
}, isClosed:function(a) {
  return null === a.fd;
}, llseek:function(a, b, c) {
  if (FS.isClosed(a)) {
    throw new FS.ErrnoError(8);
  }
  if (!a.seekable || !a.stream_ops.llseek) {
    throw new FS.ErrnoError(70);
  }
  if (0 != c && 1 != c && 2 != c) {
    throw new FS.ErrnoError(28);
  }
  a.position = a.stream_ops.llseek(a, b, c);
  a.ungotten = [];
  return a.position;
}, read:function(a, b, c, d, e) {
  if (0 > d || 0 > e) {
    throw new FS.ErrnoError(28);
  }
  if (FS.isClosed(a)) {
    throw new FS.ErrnoError(8);
  }
  if (1 === (a.flags & 2097155)) {
    throw new FS.ErrnoError(8);
  }
  if (FS.isDir(a.node.mode)) {
    throw new FS.ErrnoError(31);
  }
  if (!a.stream_ops.read) {
    throw new FS.ErrnoError(28);
  }
  var g = "undefined" != typeof e;
  if (!g) {
    e = a.position;
  } else if (!a.seekable) {
    throw new FS.ErrnoError(70);
  }
  b = a.stream_ops.read(a, b, c, d, e);
  g || (a.position += b);
  return b;
}, write:function(a, b, c, d, e, g) {
  if (0 > d || 0 > e) {
    throw new FS.ErrnoError(28);
  }
  if (FS.isClosed(a)) {
    throw new FS.ErrnoError(8);
  }
  if (0 === (a.flags & 2097155)) {
    throw new FS.ErrnoError(8);
  }
  if (FS.isDir(a.node.mode)) {
    throw new FS.ErrnoError(31);
  }
  if (!a.stream_ops.write) {
    throw new FS.ErrnoError(28);
  }
  a.seekable && a.flags & 1024 && FS.llseek(a, 0, 2);
  var f = "undefined" != typeof e;
  if (!f) {
    e = a.position;
  } else if (!a.seekable) {
    throw new FS.ErrnoError(70);
  }
  b = a.stream_ops.write(a, b, c, d, e, g);
  f || (a.position += b);
  return b;
}, allocate:function(a, b, c) {
  if (FS.isClosed(a)) {
    throw new FS.ErrnoError(8);
  }
  if (0 > b || 0 >= c) {
    throw new FS.ErrnoError(28);
  }
  if (0 === (a.flags & 2097155)) {
    throw new FS.ErrnoError(8);
  }
  if (!FS.isFile(a.node.mode) && !FS.isDir(a.node.mode)) {
    throw new FS.ErrnoError(43);
  }
  if (!a.stream_ops.allocate) {
    throw new FS.ErrnoError(138);
  }
  a.stream_ops.allocate(a, b, c);
}, mmap:function(a, b, c, d, e) {
  if (0 !== (d & 2) && 0 === (e & 2) && 2 !== (a.flags & 2097155)) {
    throw new FS.ErrnoError(2);
  }
  if (1 === (a.flags & 2097155)) {
    throw new FS.ErrnoError(2);
  }
  if (!a.stream_ops.mmap) {
    throw new FS.ErrnoError(43);
  }
  return a.stream_ops.mmap(a, b, c, d, e);
}, msync:function(a, b, c, d, e) {
  return a.stream_ops.msync ? a.stream_ops.msync(a, b, c, d, e) : 0;
}, munmap:function(a) {
  return 0;
}, ioctl:function(a, b, c) {
  if (!a.stream_ops.ioctl) {
    throw new FS.ErrnoError(59);
  }
  return a.stream_ops.ioctl(a, b, c);
}, readFile:function(a, b) {
  b = void 0 === b ? {} : b;
  b.flags = b.flags || 0;
  b.encoding = b.encoding || "binary";
  if ("utf8" !== b.encoding && "binary" !== b.encoding) {
    throw Error('Invalid encoding type "' + b.encoding + '"');
  }
  var c, d = FS.open(a, b.flags);
  a = FS.stat(a).size;
  var e = new Uint8Array(a);
  FS.read(d, e, 0, a, 0);
  "utf8" === b.encoding ? c = UTF8ArrayToString(e, 0) : "binary" === b.encoding && (c = e);
  FS.close(d);
  return c;
}, writeFile:function(a, b, c) {
  c = void 0 === c ? {} : c;
  c.flags = c.flags || 577;
  a = FS.open(a, c.flags, c.mode);
  if ("string" == typeof b) {
    var d = new Uint8Array(lengthBytesUTF8(b) + 1);
    b = stringToUTF8Array(b, d, 0, d.length);
    FS.write(a, d, 0, b, void 0, c.canOwn);
  } else if (ArrayBuffer.isView(b)) {
    FS.write(a, b, 0, b.byteLength, void 0, c.canOwn);
  } else {
    throw Error("Unsupported data type");
  }
  FS.close(a);
}, cwd:function() {
  return FS.currentPath;
}, chdir:function(a) {
  a = FS.lookupPath(a, {follow:!0});
  if (null === a.node) {
    throw new FS.ErrnoError(44);
  }
  if (!FS.isDir(a.node.mode)) {
    throw new FS.ErrnoError(54);
  }
  var b = FS.nodePermissions(a.node, "x");
  if (b) {
    throw new FS.ErrnoError(b);
  }
  FS.currentPath = a.path;
}, createDefaultDirectories:function() {
  FS.mkdir("/tmp");
  FS.mkdir("/home");
  FS.mkdir("/home/web_user");
}, createDefaultDevices:function() {
  FS.mkdir("/dev");
  FS.registerDevice(FS.makedev(1, 3), {read:function() {
    return 0;
  }, write:function(d, e, g, f, h) {
    return f;
  }});
  FS.mkdev("/dev/null", FS.makedev(1, 3));
  TTY.register(FS.makedev(5, 0), TTY.default_tty_ops);
  TTY.register(FS.makedev(6, 0), TTY.default_tty1_ops);
  FS.mkdev("/dev/tty", FS.makedev(5, 0));
  FS.mkdev("/dev/tty1", FS.makedev(6, 0));
  var a = new Uint8Array(1024), b = 0, c = function() {
    0 === b && (b = randomFill(a).byteLength);
    return a[--b];
  };
  FS.createDevice("/dev", "random", c);
  FS.createDevice("/dev", "urandom", c);
  FS.mkdir("/dev/shm");
  FS.mkdir("/dev/shm/tmp");
}, createSpecialDirectories:function() {
  FS.mkdir("/proc");
  var a = FS.mkdir("/proc/self");
  FS.mkdir("/proc/self/fd");
  FS.mount({mount:function() {
    var b = FS.createNode(a, "fd", 16895, 73);
    b.node_ops = {lookup:function(c, d) {
      var e = FS.getStreamChecked(+d);
      c = {parent:null, mount:{mountpoint:"fake"}, node_ops:{readlink:function() {
        return e.path;
      }}};
      return c.parent = c;
    }};
    return b;
  }}, {}, "/proc/self/fd");
}, createStandardStreams:function() {
  Module.stdin ? FS.createDevice("/dev", "stdin", Module.stdin) : FS.symlink("/dev/tty", "/dev/stdin");
  Module.stdout ? FS.createDevice("/dev", "stdout", null, Module.stdout) : FS.symlink("/dev/tty", "/dev/stdout");
  Module.stderr ? FS.createDevice("/dev", "stderr", null, Module.stderr) : FS.symlink("/dev/tty1", "/dev/stderr");
  FS.open("/dev/stdin", 0);
  FS.open("/dev/stdout", 1);
  FS.open("/dev/stderr", 1);
}, ensureErrnoError:function() {
  FS.ErrnoError || (FS.ErrnoError = function(a, b) {
    this.name = "ErrnoError";
    this.node = b;
    this.setErrno = function(c) {
      this.errno = c;
    };
    this.setErrno(a);
    this.message = "FS error";
  }, FS.ErrnoError.prototype = Error(), FS.ErrnoError.prototype.constructor = FS.ErrnoError, [44].forEach(function(a) {
    FS.genericErrors[a] = new FS.ErrnoError(a);
    FS.genericErrors[a].stack = "<generic error, no stack>";
  }));
}, staticInit:function() {
  FS.ensureErrnoError();
  FS.nameTable = Array(4096);
  FS.mount(MEMFS, {}, "/");
  FS.createDefaultDirectories();
  FS.createDefaultDevices();
  FS.createSpecialDirectories();
  FS.filesystems = {MEMFS:MEMFS};
}, init:function(a, b, c) {
  FS.init.initialized = !0;
  FS.ensureErrnoError();
  Module.stdin = a || Module.stdin;
  Module.stdout = b || Module.stdout;
  Module.stderr = c || Module.stderr;
  FS.createStandardStreams();
}, quit:function() {
  FS.init.initialized = !1;
  for (var a = 0; a < FS.streams.length; a++) {
    var b = FS.streams[a];
    b && FS.close(b);
  }
}, findObject:function(a, b) {
  a = FS.analyzePath(a, b);
  return a.exists ? a.object : null;
}, analyzePath:function(a, b) {
  try {
    var c = FS.lookupPath(a, {follow:!b});
    a = c.path;
  } catch (e) {
  }
  var d = {isRoot:!1, exists:!1, error:0, name:null, path:null, object:null, parentExists:!1, parentPath:null, parentObject:null};
  try {
    c = FS.lookupPath(a, {parent:!0}), d.parentExists = !0, d.parentPath = c.path, d.parentObject = c.node, d.name = PATH.basename(a), c = FS.lookupPath(a, {follow:!b}), d.exists = !0, d.path = c.path, d.object = c.node, d.name = c.node.name, d.isRoot = "/" === c.path;
  } catch (e) {
    d.error = e.errno;
  }
  return d;
}, createPath:function(a, b, c, d) {
  a = "string" == typeof a ? a : FS.getPath(a);
  for (b = b.split("/").reverse(); b.length;) {
    if (c = b.pop()) {
      var e = PATH.join2(a, c);
      try {
        FS.mkdir(e);
      } catch (g) {
      }
      a = e;
    }
  }
  return e;
}, createFile:function(a, b, c, d, e) {
  a = PATH.join2("string" == typeof a ? a : FS.getPath(a), b);
  d = FS_getMode(d, e);
  return FS.create(a, d);
}, createDataFile:function(a, b, c, d, e, g) {
  var f = b;
  a && (a = "string" == typeof a ? a : FS.getPath(a), f = b ? PATH.join2(a, b) : a);
  a = FS_getMode(d, e);
  f = FS.create(f, a);
  if (c) {
    if ("string" == typeof c) {
      b = Array(c.length);
      d = 0;
      for (e = c.length; d < e; ++d) {
        b[d] = c.charCodeAt(d);
      }
      c = b;
    }
    FS.chmod(f, a | 146);
    b = FS.open(f, 577);
    FS.write(b, c, 0, c.length, 0, g);
    FS.close(b);
    FS.chmod(f, a);
  }
}, createDevice:function(a, b, c, d) {
  a = PATH.join2("string" == typeof a ? a : FS.getPath(a), b);
  b = FS_getMode(!!c, !!d);
  FS.createDevice.major || (FS.createDevice.major = 64);
  var e = FS.makedev(FS.createDevice.major++, 0);
  FS.registerDevice(e, {open:function(g) {
    g.seekable = !1;
  }, close:function(g) {
    d && d.buffer && d.buffer.length && d(10);
  }, read:function(g, f, h, k, l) {
    for (var m = l = 0; m < k; m++) {
      try {
        var n = c();
      } catch (p) {
        throw new FS.ErrnoError(29);
      }
      if (void 0 === n && 0 === l) {
        throw new FS.ErrnoError(6);
      }
      if (null === n || void 0 === n) {
        break;
      }
      l++;
      f[h + m] = n;
    }
    l && (g.node.timestamp = Date.now());
    return l;
  }, write:function(g, f, h, k, l) {
    for (l = 0; l < k; l++) {
      try {
        d(f[h + l]);
      } catch (m) {
        throw new FS.ErrnoError(29);
      }
    }
    k && (g.node.timestamp = Date.now());
    return l;
  }});
  return FS.mkdev(a, b, e);
}, forceLoadFile:function(a) {
  if (a.isDevice || a.isFolder || a.link || a.contents) {
    return !0;
  }
  if ("undefined" != typeof XMLHttpRequest) {
    throw Error("Lazy loading should have been performed (contents set) in createLazyFile, but it was not. Lazy loading only works in web workers. Use --embed-file or --preload-file in emcc on the main thread.");
  }
  if (read_) {
    try {
      a.contents = intArrayFromString(read_(a.url), !0), a.usedBytes = a.contents.length;
    } catch (b) {
      throw new FS.ErrnoError(29);
    }
  } else {
    throw Error("Cannot load without read() or XMLHttpRequest.");
  }
}, createLazyFile:function(a, b, c, d, e) {
  function g() {
    this.lengthKnown = !1;
    this.chunks = [];
  }
  function f(m, n, p, q, r) {
    m = m.node.contents;
    if (r >= m.length) {
      return 0;
    }
    q = Math.min(m.length - r, q);
    if (m.slice) {
      for (var t = 0; t < q; t++) {
        n[p + t] = m[r + t];
      }
    } else {
      for (t = 0; t < q; t++) {
        n[p + t] = m.get(r + t);
      }
    }
    return q;
  }
  g.prototype.get = function(m) {
    if (!(m > this.length - 1 || 0 > m)) {
      var n = m % this.chunkSize;
      return this.getter(m / this.chunkSize | 0)[n];
    }
  };
  g.prototype.setDataGetter = function(m) {
    this.getter = m;
  };
  g.prototype.cacheLength = function() {
    var m = new XMLHttpRequest();
    m.open("HEAD", c, !1);
    m.send(null);
    if (!(200 <= m.status && 300 > m.status || 304 === m.status)) {
      throw Error("Couldn't load " + c + ". Status: " + m.status);
    }
    var n = Number(m.getResponseHeader("Content-length")), p, q = (p = m.getResponseHeader("Accept-Ranges")) && "bytes" === p;
    m = (p = m.getResponseHeader("Content-Encoding")) && "gzip" === p;
    var r = 1048576;
    q || (r = n);
    var t = this;
    t.setDataGetter(function(v) {
      var x = v * r, w = (v + 1) * r - 1;
      w = Math.min(w, n - 1);
      if ("undefined" == typeof t.chunks[v]) {
        var y = t.chunks;
        if (x > w) {
          throw Error("invalid range (" + x + ", " + w + ") or no bytes requested!");
        }
        if (w > n - 1) {
          throw Error("only " + n + " bytes available! programmer error!");
        }
        var u = new XMLHttpRequest();
        u.open("GET", c, !1);
        n !== r && u.setRequestHeader("Range", "bytes=" + x + "-" + w);
        u.responseType = "arraybuffer";
        u.overrideMimeType && u.overrideMimeType("text/plain; charset=x-user-defined");
        u.send(null);
        if (!(200 <= u.status && 300 > u.status || 304 === u.status)) {
          throw Error("Couldn't load " + c + ". Status: " + u.status);
        }
        x = void 0 !== u.response ? new Uint8Array(u.response || []) : intArrayFromString(u.responseText || "", !0);
        y[v] = x;
      }
      if ("undefined" == typeof t.chunks[v]) {
        throw Error("doXHR failed!");
      }
      return t.chunks[v];
    });
    if (m || !n) {
      r = n = 1, r = n = this.getter(0).length, out("LazyFiles on gzip forces download of the whole file when length is accessed");
    }
    this._length = n;
    this._chunkSize = r;
    this.lengthKnown = !0;
  };
  if ("undefined" != typeof XMLHttpRequest) {
    if (!ENVIRONMENT_IS_WORKER) {
      throw "Cannot do synchronous binary XHRs outside webworkers in modern browsers. Use --embed-file or --preload-file in emcc";
    }
    var h = new g();
    Object.defineProperties(h, {length:{get:function() {
      this.lengthKnown || this.cacheLength();
      return this._length;
    }}, chunkSize:{get:function() {
      this.lengthKnown || this.cacheLength();
      return this._chunkSize;
    }}});
    h = {isDevice:!1, contents:h};
  } else {
    h = {isDevice:!1, url:c};
  }
  var k = FS.createFile(a, b, h, d, e);
  h.contents ? k.contents = h.contents : h.url && (k.contents = null, k.url = h.url);
  Object.defineProperties(k, {usedBytes:{get:function() {
    return this.contents.length;
  }}});
  var l = {};
  Object.keys(k.stream_ops).forEach(function(m) {
    var n = k.stream_ops[m];
    l[m] = function() {
      FS.forceLoadFile(k);
      return n.apply(null, arguments);
    };
  });
  l.read = function(m, n, p, q, r) {
    FS.forceLoadFile(k);
    return f(m, n, p, q, r);
  };
  l.mmap = function(m, n, p, q, r) {
    FS.forceLoadFile(k);
    q = mmapAlloc(n);
    if (!q) {
      throw new FS.ErrnoError(48);
    }
    f(m, HEAP8, q, n, p);
    return {ptr:q, allocated:!0};
  };
  k.stream_ops = l;
  return k;
}}, UTF8ToString = function(a, b) {
  return a ? UTF8ArrayToString(HEAPU8, a, b) : "";
}, SYSCALLS = {DEFAULT_POLLMASK:5, calculateAt:function(a, b, c) {
  if (PATH.isAbs(b)) {
    return b;
  }
  a = -100 === a ? FS.cwd() : SYSCALLS.getStreamFromFD(a).path;
  if (0 == b.length) {
    if (!c) {
      throw new FS.ErrnoError(44);
    }
    return a;
  }
  return PATH.join2(a, b);
}, doStat:function(a, b, c) {
  try {
    var d = a(b);
  } catch (g) {
    if (g && g.node && PATH.normalize(b) !== PATH.normalize(FS.getPath(g.node))) {
      return -54;
    }
    throw g;
  }
  HEAP32[c >> 2] = d.dev;
  HEAP32[c + 4 >> 2] = d.mode;
  HEAPU32[c + 8 >> 2] = d.nlink;
  HEAP32[c + 12 >> 2] = d.uid;
  HEAP32[c + 16 >> 2] = d.gid;
  HEAP32[c + 20 >> 2] = d.rdev;
  tempI64 = [d.size >>> 0, (tempDouble = d.size, 1 <= +Math.abs(tempDouble) ? 0 < tempDouble ? +Math.floor(tempDouble / 4294967296) >>> 0 : ~~+Math.ceil((tempDouble - +(~~tempDouble >>> 0)) / 4294967296) >>> 0 : 0)];
  HEAP32[c + 24 >> 2] = tempI64[0];
  HEAP32[c + 28 >> 2] = tempI64[1];
  HEAP32[c + 32 >> 2] = 4096;
  HEAP32[c + 36 >> 2] = d.blocks;
  a = d.atime.getTime();
  b = d.mtime.getTime();
  var e = d.ctime.getTime();
  tempI64 = [Math.floor(a / 1E3) >>> 0, (tempDouble = Math.floor(a / 1E3), 1 <= +Math.abs(tempDouble) ? 0 < tempDouble ? +Math.floor(tempDouble / 4294967296) >>> 0 : ~~+Math.ceil((tempDouble - +(~~tempDouble >>> 0)) / 4294967296) >>> 0 : 0)];
  HEAP32[c + 40 >> 2] = tempI64[0];
  HEAP32[c + 44 >> 2] = tempI64[1];
  HEAPU32[c + 48 >> 2] = a % 1E3 * 1E3;
  tempI64 = [Math.floor(b / 1E3) >>> 0, (tempDouble = Math.floor(b / 1E3), 1 <= +Math.abs(tempDouble) ? 0 < tempDouble ? +Math.floor(tempDouble / 4294967296) >>> 0 : ~~+Math.ceil((tempDouble - +(~~tempDouble >>> 0)) / 4294967296) >>> 0 : 0)];
  HEAP32[c + 56 >> 2] = tempI64[0];
  HEAP32[c + 60 >> 2] = tempI64[1];
  HEAPU32[c + 64 >> 2] = b % 1E3 * 1E3;
  tempI64 = [Math.floor(e / 1E3) >>> 0, (tempDouble = Math.floor(e / 1E3), 1 <= +Math.abs(tempDouble) ? 0 < tempDouble ? +Math.floor(tempDouble / 4294967296) >>> 0 : ~~+Math.ceil((tempDouble - +(~~tempDouble >>> 0)) / 4294967296) >>> 0 : 0)];
  HEAP32[c + 72 >> 2] = tempI64[0];
  HEAP32[c + 76 >> 2] = tempI64[1];
  HEAPU32[c + 80 >> 2] = e % 1E3 * 1E3;
  tempI64 = [d.ino >>> 0, (tempDouble = d.ino, 1 <= +Math.abs(tempDouble) ? 0 < tempDouble ? +Math.floor(tempDouble / 4294967296) >>> 0 : ~~+Math.ceil((tempDouble - +(~~tempDouble >>> 0)) / 4294967296) >>> 0 : 0)];
  HEAP32[c + 88 >> 2] = tempI64[0];
  HEAP32[c + 92 >> 2] = tempI64[1];
  return 0;
}, doMsync:function(a, b, c, d, e) {
  if (!FS.isFile(b.node.mode)) {
    throw new FS.ErrnoError(43);
  }
  if (d & 2) {
    return 0;
  }
  a = HEAPU8.slice(a, a + c);
  FS.msync(b, a, e, c, d);
}, varargs:void 0, get:function() {
  var a = HEAP32[+SYSCALLS.varargs >> 2];
  SYSCALLS.varargs += 4;
  return a;
}, getp:function() {
  return SYSCALLS.get();
}, getStr:function(a) {
  return UTF8ToString(a);
}, getStreamFromFD:function(a) {
  return FS.getStreamChecked(a);
}};
function ___syscall_fcntl64(a, b, c) {
  SYSCALLS.varargs = c;
  try {
    var d = SYSCALLS.getStreamFromFD(a);
    switch(b) {
      case 0:
        var e = SYSCALLS.get();
        if (0 > e) {
          return -28;
        }
        for (; FS.streams[e];) {
          e++;
        }
        return FS.createStream(d, e).fd;
      case 1:
      case 2:
        return 0;
      case 3:
        return d.flags;
      case 4:
        return e = SYSCALLS.get(), d.flags |= e, 0;
      case 5:
        return e = SYSCALLS.getp(), HEAP16[e + 0 >> 1] = 2, 0;
      case 6:
      case 7:
        return 0;
      case 16:
      case 8:
        return -28;
      case 9:
        return setErrNo(28), -1;
      default:
        return -28;
    }
  } catch (g) {
    if ("undefined" == typeof FS || "ErrnoError" !== g.name) {
      throw g;
    }
    return -g.errno;
  }
}
function ___syscall_ioctl(a, b, c) {
  SYSCALLS.varargs = c;
  try {
    var d = SYSCALLS.getStreamFromFD(a);
    switch(b) {
      case 21509:
        return d.tty ? 0 : -59;
      case 21505:
        if (!d.tty) {
          return -59;
        }
        if (d.tty.ops.ioctl_tcgets) {
          var e = d.tty.ops.ioctl_tcgets(d), g = SYSCALLS.getp();
          HEAP32[g >> 2] = e.c_iflag || 0;
          HEAP32[g + 4 >> 2] = e.c_oflag || 0;
          HEAP32[g + 8 >> 2] = e.c_cflag || 0;
          HEAP32[g + 12 >> 2] = e.c_lflag || 0;
          for (var f = 0; 32 > f; f++) {
            HEAP8[g + f + 17 >> 0] = e.c_cc[f] || 0;
          }
        }
        return 0;
      case 21510:
      case 21511:
      case 21512:
        return d.tty ? 0 : -59;
      case 21506:
      case 21507:
      case 21508:
        if (!d.tty) {
          return -59;
        }
        if (d.tty.ops.ioctl_tcsets) {
          g = SYSCALLS.getp();
          var h = HEAP32[g >> 2], k = HEAP32[g + 4 >> 2], l = HEAP32[g + 8 >> 2], m = HEAP32[g + 12 >> 2];
          a = [];
          for (f = 0; 32 > f; f++) {
            a.push(HEAP8[g + f + 17 >> 0]);
          }
          return d.tty.ops.ioctl_tcsets(d.tty, b, {c_iflag:h, c_oflag:k, c_cflag:l, c_lflag:m, c_cc:a});
        }
        return 0;
      case 21519:
        if (!d.tty) {
          return -59;
        }
        g = SYSCALLS.getp();
        return HEAP32[g >> 2] = 0;
      case 21520:
        return d.tty ? -28 : -59;
      case 21531:
        return g = SYSCALLS.getp(), FS.ioctl(d, b, g);
      case 21523:
        if (!d.tty) {
          return -59;
        }
        if (d.tty.ops.ioctl_tiocgwinsz) {
          var n = d.tty.ops.ioctl_tiocgwinsz(d.tty);
          g = SYSCALLS.getp();
          HEAP16[g >> 1] = n[0];
          HEAP16[g + 2 >> 1] = n[1];
        }
        return 0;
      case 21524:
        return d.tty ? 0 : -59;
      case 21515:
        return d.tty ? 0 : -59;
      default:
        return -28;
    }
  } catch (p) {
    if ("undefined" == typeof FS || "ErrnoError" !== p.name) {
      throw p;
    }
    return -p.errno;
  }
}
function ___syscall_openat(a, b, c, d) {
  SYSCALLS.varargs = d;
  try {
    b = SYSCALLS.getStr(b);
    b = SYSCALLS.calculateAt(a, b);
    var e = d ? SYSCALLS.get() : 0;
    return FS.open(b, c, e).fd;
  } catch (g) {
    if ("undefined" == typeof FS || "ErrnoError" !== g.name) {
      throw g;
    }
    return -g.errno;
  }
}
var __emscripten_fs_load_embedded_files = function(a) {
  do {
    var b = HEAPU32[a >> 2];
    a += 4;
    var c = HEAPU32[a >> 2];
    a += 4;
    var d = HEAPU32[a >> 2];
    a += 4;
    b = UTF8ToString(b);
    FS.createPath("/", PATH.dirname(b), !0, !0);
    FS.createDataFile(b, null, HEAP8.subarray(d, d + c), !0, !0, !0);
  } while (HEAPU32[a >> 2]);
}, _abort = function() {
  abort("");
}, readEmAsmArgsArray = [], readEmAsmArgs = function(a, b) {
  readEmAsmArgsArray.length = 0;
  for (var c; c = HEAPU8[a++];) {
    var d = 105 != c;
    d &= 112 != c;
    b += d && b % 8 ? 4 : 0;
    readEmAsmArgsArray.push(112 == c ? HEAPU32[b >> 2] : 105 == c ? HEAP32[b >> 2] : HEAPF64[b >> 3]);
    b += d ? 8 : 4;
  }
  return readEmAsmArgsArray;
}, runEmAsmFunction = function(a, b, c) {
  b = readEmAsmArgs(b, c);
  return ASM_CONSTS[a].apply(null, b);
}, _emscripten_asm_const_double = function(a, b, c) {
  return runEmAsmFunction(a, b, c);
}, _emscripten_asm_const_int = function(a, b, c) {
  return runEmAsmFunction(a, b, c);
}, _emscripten_date_now = function() {
  return Date.now();
}, _emscripten_get_now;
ENVIRONMENT_IS_NODE && (global.performance = require("perf_hooks").performance);
_emscripten_get_now = "undefined" != typeof performance && performance.now ? function() {
  return performance.now();
} : Date.now;
var _emscripten_memcpy_js = Uint8Array.prototype.copyWithin ? function(a, b, c) {
  return HEAPU8.copyWithin(a, b, b + c);
} : function(a, b, c) {
  return HEAPU8.set(HEAPU8.subarray(b, b + c), a);
}, _emscripten_set_main_loop_timing = function(a, b) {
  Browser.mainLoop.timingMode = a;
  Browser.mainLoop.timingValue = b;
  if (!Browser.mainLoop.func) {
    return 1;
  }
  Browser.mainLoop.running || (Browser.mainLoop.running = !0);
  if (0 == a) {
    Browser.mainLoop.scheduler = function() {
      var d = Math.max(0, Browser.mainLoop.tickStartTime + b - _emscripten_get_now()) | 0;
      setTimeout(Browser.mainLoop.runner, d);
    }, Browser.mainLoop.method = "timeout";
  } else if (1 == a) {
    Browser.mainLoop.scheduler = function() {
      Browser.requestAnimationFrame(Browser.mainLoop.runner);
    }, Browser.mainLoop.method = "rAF";
  } else if (2 == a) {
    if ("undefined" == typeof Browser.setImmediate) {
      if ("undefined" == typeof setImmediate) {
        var c = [];
        addEventListener("message", function(d) {
          if ("setimmediate" === d.data || "setimmediate" === d.data.target) {
            d.stopPropagation(), c.shift()();
          }
        }, !0);
        Browser.setImmediate = function(d) {
          c.push(d);
          ENVIRONMENT_IS_WORKER ? (void 0 === Module.setImmediates && (Module.setImmediates = []), Module.setImmediates.push(d), postMessage({target:"setimmediate"})) : postMessage("setimmediate", "*");
        };
      } else {
        Browser.setImmediate = setImmediate;
      }
    }
    Browser.mainLoop.scheduler = function() {
      Browser.setImmediate(Browser.mainLoop.runner);
    };
    Browser.mainLoop.method = "immediate";
  }
  return 0;
}, setMainLoop = function(a, b, c, d, e) {
  assert(!Browser.mainLoop.func, "emscripten_set_main_loop: there can only be one main loop function at once: call emscripten_cancel_main_loop to cancel the previous one before setting a new one with different parameters.");
  Browser.mainLoop.func = a;
  Browser.mainLoop.arg = d;
  var g = Browser.mainLoop.currentlyRunningMainloop;
  Browser.mainLoop.running = !1;
  Browser.mainLoop.runner = function() {
    if (!ABORT) {
      if (0 < Browser.mainLoop.queue.length) {
        Date.now();
        var f = Browser.mainLoop.queue.shift();
        f.func(f.arg);
        if (Browser.mainLoop.remainingBlockers) {
          var h = Browser.mainLoop.remainingBlockers, k = 0 == h % 1 ? h - 1 : Math.floor(h);
          Browser.mainLoop.remainingBlockers = f.counted ? k : (8 * h + (k + .5)) / 9;
        }
        Browser.mainLoop.updateStatus();
        g < Browser.mainLoop.currentlyRunningMainloop || setTimeout(Browser.mainLoop.runner, 0);
      } else {
        g < Browser.mainLoop.currentlyRunningMainloop || (Browser.mainLoop.currentFrameNumber = Browser.mainLoop.currentFrameNumber + 1 | 0, 1 == Browser.mainLoop.timingMode && 1 < Browser.mainLoop.timingValue && 0 != Browser.mainLoop.currentFrameNumber % Browser.mainLoop.timingValue ? Browser.mainLoop.scheduler() : (0 == Browser.mainLoop.timingMode && (Browser.mainLoop.tickStartTime = _emscripten_get_now()), GL.newRenderingFrameStarted(), Browser.mainLoop.runIter(a), g < Browser.mainLoop.currentlyRunningMainloop || 
        ("object" == typeof SDL && SDL.audio && SDL.audio.queueNewAudioData && SDL.audio.queueNewAudioData(), Browser.mainLoop.scheduler())));
      }
    }
  };
  e || (b && 0 < b ? _emscripten_set_main_loop_timing(0, 1E3 / b) : _emscripten_set_main_loop_timing(1, 1), Browser.mainLoop.scheduler());
  if (c) {
    throw "unwind";
  }
}, handleException = function(a) {
  if (a instanceof ExitStatus || "unwind" == a) {
    return EXITSTATUS;
  }
  quit_(1, a);
}, runtimeKeepaliveCounter = 0, keepRuntimeAlive = function() {
  return noExitRuntime || 0 < runtimeKeepaliveCounter;
}, _proc_exit = function(a) {
  EXITSTATUS = a;
  if (!keepRuntimeAlive()) {
    if (Module.onExit) {
      Module.onExit(a);
    }
    ABORT = !0;
  }
  quit_(a, new ExitStatus(a));
}, exitJS = function(a, b) {
  EXITSTATUS = a;
  _proc_exit(a);
}, _exit = exitJS, maybeExit = function() {
  if (!keepRuntimeAlive()) {
    try {
      _exit(EXITSTATUS);
    } catch (a) {
      handleException(a);
    }
  }
}, callUserCallback = function(a) {
  if (!ABORT) {
    try {
      a(), maybeExit();
    } catch (b) {
      handleException(b);
    }
  }
}, safeSetTimeout = function(a, b) {
  return setTimeout(function() {
    callUserCallback(a);
  }, b);
}, warnOnce = function(a) {
  warnOnce.shown || (warnOnce.shown = {});
  warnOnce.shown[a] || (warnOnce.shown[a] = 1, ENVIRONMENT_IS_NODE && (a = "warning: " + a), err(a));
}, Browser = {mainLoop:{running:!1, scheduler:null, method:"", currentlyRunningMainloop:0, func:null, arg:0, timingMode:0, timingValue:0, currentFrameNumber:0, queue:[], pause:function() {
  Browser.mainLoop.scheduler = null;
  Browser.mainLoop.currentlyRunningMainloop++;
}, resume:function() {
  Browser.mainLoop.currentlyRunningMainloop++;
  var a = Browser.mainLoop.timingMode, b = Browser.mainLoop.timingValue, c = Browser.mainLoop.func;
  Browser.mainLoop.func = null;
  setMainLoop(c, 0, !1, Browser.mainLoop.arg, !0);
  _emscripten_set_main_loop_timing(a, b);
  Browser.mainLoop.scheduler();
}, updateStatus:function() {
  if (Module.setStatus) {
    var a = Module.statusMessage || "Please wait...", b = Browser.mainLoop.remainingBlockers, c = Browser.mainLoop.expectedBlockers;
    b ? b < c ? Module.setStatus(a + " (" + (c - b) + "/" + c + ")") : Module.setStatus(a) : Module.setStatus("");
  }
}, runIter:function(a) {
  ABORT || Module.preMainLoop && !1 === Module.preMainLoop() || (callUserCallback(a), Module.postMainLoop && Module.postMainLoop());
}}, isFullscreen:!1, pointerLock:!1, moduleContextCreatedCallbacks:[], workers:[], init:function() {
  function a() {
    Browser.pointerLock = document.pointerLockElement === Module.canvas || document.mozPointerLockElement === Module.canvas || document.webkitPointerLockElement === Module.canvas || document.msPointerLockElement === Module.canvas;
  }
  if (!Browser.initted) {
    Browser.initted = !0;
    preloadPlugins.push({canHandle:function(c) {
      return !Module.noImageDecoding && /\.(jpg|jpeg|png|bmp)$/i.test(c);
    }, handle:function(c, d, e, g) {
      var f = new Blob([c], {type:Browser.getMimetype(d)});
      f.size !== c.length && (f = new Blob([(new Uint8Array(c)).buffer], {type:Browser.getMimetype(d)}));
      var h = URL.createObjectURL(f), k = new Image();
      k.onload = function() {
        assert(k.complete, "Image " + d + " could not be decoded");
        var l = document.createElement("canvas");
        l.width = k.width;
        l.height = k.height;
        l.getContext("2d").drawImage(k, 0, 0);
        preloadedImages[d] = l;
        URL.revokeObjectURL(h);
        e && e(c);
      };
      k.onerror = function(l) {
        err("Image " + h + " could not be decoded");
        g && g();
      };
      k.src = h;
    }});
    preloadPlugins.push({canHandle:function(c) {
      return !Module.noAudioDecoding && c.substr(-4) in {".ogg":1, ".wav":1, ".mp3":1};
    }, handle:function(c, d, e, g) {
      function f(l) {
        h || (h = !0, preloadedAudios[d] = l, e && e(c));
      }
      var h = !1;
      g = new Blob([c], {type:Browser.getMimetype(d)});
      g = URL.createObjectURL(g);
      var k = new Audio();
      k.addEventListener("canplaythrough", function() {
        return f(k);
      }, !1);
      k.onerror = function(l) {
        if (!h) {
          err("warning: browser could not fully decode audio " + d + ", trying slower base64 approach");
          l = "data:audio/x-" + d.substr(-3) + ";base64,";
          for (var m = "", n = 0, p = 0, q = 0; q < c.length; q++) {
            for (n = n << 8 | c[q], p += 8; 6 <= p;) {
              var r = n >> p - 6 & 63;
              p -= 6;
              m += "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"[r];
            }
          }
          2 == p ? (m += "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"[(n & 3) << 4], m += "==") : 4 == p && (m += "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"[(n & 15) << 2], m += "=");
          k.src = l + m;
          f(k);
        }
      };
      k.src = g;
      safeSetTimeout(function() {
        f(k);
      }, 1E4);
    }});
    var b = Module.canvas;
    b && (b.requestPointerLock = b.requestPointerLock || b.mozRequestPointerLock || b.webkitRequestPointerLock || b.msRequestPointerLock || function() {
    }, b.exitPointerLock = document.exitPointerLock || document.mozExitPointerLock || document.webkitExitPointerLock || document.msExitPointerLock || function() {
    }, b.exitPointerLock = b.exitPointerLock.bind(document), document.addEventListener("pointerlockchange", a, !1), document.addEventListener("mozpointerlockchange", a, !1), document.addEventListener("webkitpointerlockchange", a, !1), document.addEventListener("mspointerlockchange", a, !1), Module.elementPointerLock && b.addEventListener("click", function(c) {
      !Browser.pointerLock && Module.canvas.requestPointerLock && (Module.canvas.requestPointerLock(), c.preventDefault());
    }, !1));
  }
}, createContext:function(a, b, c, d) {
  if (b && Module.ctx && a == Module.canvas) {
    return Module.ctx;
  }
  var e;
  if (b) {
    var g = {antialias:!1, alpha:!1, majorVersion:1};
    if (d) {
      for (var f in d) {
        g[f] = d[f];
      }
    }
    if ("undefined" != typeof GL && (e = GL.createContext(a, g))) {
      var h = GL.getContext(e).GLctx;
    }
  } else {
    h = a.getContext("2d");
  }
  if (!h) {
    return null;
  }
  c && (b || assert("undefined" == typeof GLctx, "cannot set in module if GLctx is used, but we are a non-GL context that would replace it"), Module.ctx = h, b && GL.makeContextCurrent(e), Module.useWebGL = b, Browser.moduleContextCreatedCallbacks.forEach(function(k) {
    return k();
  }), Browser.init());
  return h;
}, destroyContext:function(a, b, c) {
}, fullscreenHandlersInstalled:!1, lockPointer:void 0, resizeCanvas:void 0, requestFullscreen:function(a, b) {
  function c() {
    Browser.isFullscreen = !1;
    var g = d.parentNode;
    (document.fullscreenElement || document.mozFullScreenElement || document.msFullscreenElement || document.webkitFullscreenElement || document.webkitCurrentFullScreenElement) === g ? (d.exitFullscreen = Browser.exitFullscreen, Browser.lockPointer && d.requestPointerLock(), Browser.isFullscreen = !0, Browser.resizeCanvas ? Browser.setFullscreenCanvasSize() : Browser.updateCanvasDimensions(d)) : (g.parentNode.insertBefore(d, g), g.parentNode.removeChild(g), Browser.resizeCanvas ? Browser.setWindowedCanvasSize() : 
    Browser.updateCanvasDimensions(d));
    if (Module.onFullScreen) {
      Module.onFullScreen(Browser.isFullscreen);
    }
    if (Module.onFullscreen) {
      Module.onFullscreen(Browser.isFullscreen);
    }
  }
  Browser.lockPointer = a;
  Browser.resizeCanvas = b;
  "undefined" == typeof Browser.lockPointer && (Browser.lockPointer = !0);
  "undefined" == typeof Browser.resizeCanvas && (Browser.resizeCanvas = !1);
  var d = Module.canvas;
  Browser.fullscreenHandlersInstalled || (Browser.fullscreenHandlersInstalled = !0, document.addEventListener("fullscreenchange", c, !1), document.addEventListener("mozfullscreenchange", c, !1), document.addEventListener("webkitfullscreenchange", c, !1), document.addEventListener("MSFullscreenChange", c, !1));
  var e = document.createElement("div");
  d.parentNode.insertBefore(e, d);
  e.appendChild(d);
  e.requestFullscreen = e.requestFullscreen || e.mozRequestFullScreen || e.msRequestFullscreen || (e.webkitRequestFullscreen ? function() {
    return e.webkitRequestFullscreen(Element.ALLOW_KEYBOARD_INPUT);
  } : null) || (e.webkitRequestFullScreen ? function() {
    return e.webkitRequestFullScreen(Element.ALLOW_KEYBOARD_INPUT);
  } : null);
  e.requestFullscreen();
}, exitFullscreen:function() {
  if (!Browser.isFullscreen) {
    return !1;
  }
  (document.exitFullscreen || document.cancelFullScreen || document.mozCancelFullScreen || document.msExitFullscreen || document.webkitCancelFullScreen || function() {
  }).apply(document, []);
  return !0;
}, nextRAF:0, fakeRequestAnimationFrame:function(a) {
  var b = Date.now();
  if (0 === Browser.nextRAF) {
    Browser.nextRAF = b + 1E3 / 60;
  } else {
    for (; b + 2 >= Browser.nextRAF;) {
      Browser.nextRAF += 1E3 / 60;
    }
  }
  setTimeout(a, Math.max(Browser.nextRAF - b, 0));
}, requestAnimationFrame:function(a) {
  if ("function" == typeof requestAnimationFrame) {
    requestAnimationFrame(a);
  } else {
    var b = Browser.fakeRequestAnimationFrame;
    "undefined" != typeof window && (b = window.requestAnimationFrame || window.mozRequestAnimationFrame || window.webkitRequestAnimationFrame || window.msRequestAnimationFrame || window.oRequestAnimationFrame || b);
    b(a);
  }
}, safeSetTimeout:function(a, b) {
  return safeSetTimeout(a, b);
}, safeRequestAnimationFrame:function(a) {
  return Browser.requestAnimationFrame(function() {
    callUserCallback(a);
  });
}, getMimetype:function(a) {
  return {jpg:"image/jpeg", jpeg:"image/jpeg", png:"image/png", bmp:"image/bmp", ogg:"audio/ogg", wav:"audio/wav", mp3:"audio/mpeg"}[a.substr(a.lastIndexOf(".") + 1)];
}, getUserMedia:function(a) {
  window.getUserMedia || (window.getUserMedia = navigator.getUserMedia || navigator.mozGetUserMedia);
  window.getUserMedia(a);
}, getMovementX:function(a) {
  return a.movementX || a.mozMovementX || a.webkitMovementX || 0;
}, getMovementY:function(a) {
  return a.movementY || a.mozMovementY || a.webkitMovementY || 0;
}, getMouseWheelDelta:function(a) {
  switch(a.type) {
    case "DOMMouseScroll":
      var b = a.detail / 3;
      break;
    case "mousewheel":
      b = a.wheelDelta / 120;
      break;
    case "wheel":
      b = a.deltaY;
      switch(a.deltaMode) {
        case 0:
          b /= 100;
          break;
        case 1:
          b /= 3;
          break;
        case 2:
          b *= 80;
          break;
        default:
          throw "unrecognized mouse wheel delta mode: " + a.deltaMode;
      }break;
    default:
      throw "unrecognized mouse wheel event: " + a.type;
  }
  return b;
}, mouseX:0, mouseY:0, mouseMovementX:0, mouseMovementY:0, touches:{}, lastTouches:{}, calculateMouseEvent:function(a) {
  if (Browser.pointerLock) {
    "mousemove" != a.type && "mozMovementX" in a ? Browser.mouseMovementX = Browser.mouseMovementY = 0 : (Browser.mouseMovementX = Browser.getMovementX(a), Browser.mouseMovementY = Browser.getMovementY(a)), "undefined" != typeof SDL ? (Browser.mouseX = SDL.mouseX + Browser.mouseMovementX, Browser.mouseY = SDL.mouseY + Browser.mouseMovementY) : (Browser.mouseX += Browser.mouseMovementX, Browser.mouseY += Browser.mouseMovementY);
  } else {
    var b = Module.canvas.getBoundingClientRect(), c = Module.canvas.width, d = Module.canvas.height, e = "undefined" != typeof window.scrollX ? window.scrollX : window.pageXOffset, g = "undefined" != typeof window.scrollY ? window.scrollY : window.pageYOffset;
    if ("touchstart" === a.type || "touchend" === a.type || "touchmove" === a.type) {
      var f = a.touch;
      if (void 0 !== f) {
        if (e = f.pageX - (e + b.left), g = f.pageY - (g + b.top), e *= c / b.width, g *= d / b.height, b = {x:e, y:g}, "touchstart" === a.type) {
          Browser.lastTouches[f.identifier] = b, Browser.touches[f.identifier] = b;
        } else if ("touchend" === a.type || "touchmove" === a.type) {
          (a = Browser.touches[f.identifier]) || (a = b), Browser.lastTouches[f.identifier] = a, Browser.touches[f.identifier] = b;
        }
      }
    } else {
      f = a.pageX - (e + b.left), a = a.pageY - (g + b.top), f *= c / b.width, a *= d / b.height, Browser.mouseMovementX = f - Browser.mouseX, Browser.mouseMovementY = a - Browser.mouseY, Browser.mouseX = f, Browser.mouseY = a;
    }
  }
}, resizeListeners:[], updateResizeListeners:function() {
  var a = Module.canvas;
  Browser.resizeListeners.forEach(function(b) {
    return b(a.width, a.height);
  });
}, setCanvasSize:function(a, b, c) {
  Browser.updateCanvasDimensions(Module.canvas, a, b);
  c || Browser.updateResizeListeners();
}, windowedWidth:0, windowedHeight:0, setFullscreenCanvasSize:function() {
  "undefined" != typeof SDL && (HEAP32[SDL.screen >> 2] = HEAPU32[SDL.screen >> 2] | 8388608);
  Browser.updateCanvasDimensions(Module.canvas);
  Browser.updateResizeListeners();
}, setWindowedCanvasSize:function() {
  "undefined" != typeof SDL && (HEAP32[SDL.screen >> 2] = HEAPU32[SDL.screen >> 2] & -8388609);
  Browser.updateCanvasDimensions(Module.canvas);
  Browser.updateResizeListeners();
}, updateCanvasDimensions:function(a, b, c) {
  b && c ? (a.widthNative = b, a.heightNative = c) : (b = a.widthNative, c = a.heightNative);
  var d = b, e = c;
  Module.forcedAspectRatio && 0 < Module.forcedAspectRatio && (d / e < Module.forcedAspectRatio ? d = Math.round(e * Module.forcedAspectRatio) : e = Math.round(d / Module.forcedAspectRatio));
  if ((document.fullscreenElement || document.mozFullScreenElement || document.msFullscreenElement || document.webkitFullscreenElement || document.webkitCurrentFullScreenElement) === a.parentNode && "undefined" != typeof screen) {
    var g = Math.min(screen.width / d, screen.height / e);
    d = Math.round(d * g);
    e = Math.round(e * g);
  }
  Browser.resizeCanvas ? (a.width != d && (a.width = d), a.height != e && (a.height = e), "undefined" != typeof a.style && (a.style.removeProperty("width"), a.style.removeProperty("height"))) : (a.width != b && (a.width = b), a.height != c && (a.height = c), "undefined" != typeof a.style && (d != b || e != c ? (a.style.setProperty("width", d + "px", "important"), a.style.setProperty("height", e + "px", "important")) : (a.style.removeProperty("width"), a.style.removeProperty("height"))));
}}, _emscripten_pause_main_loop = function() {
  Browser.mainLoop.pause();
}, getHeapMax = function() {
  return 2147483648;
}, growMemory = function(a) {
  a = (a - wasmMemory.buffer.byteLength + 65535) / 65536;
  try {
    return wasmMemory.grow(a), updateMemoryViews(), 1;
  } catch (b) {
  }
}, _emscripten_resize_heap = function(a) {
  var b = HEAPU8.length;
  a >>>= 0;
  var c = getHeapMax();
  if (a > c) {
    return !1;
  }
  for (var d = 1; 4 >= d; d *= 2) {
    var e = b * (1 + .2 / d);
    e = Math.min(e, a + 100663296);
    var g = Math;
    e = Math.max(a, e);
    g = g.min.call(g, c, e + (65536 - e % 65536) % 65536);
    if (growMemory(g)) {
      return !0;
    }
  }
  return !1;
}, _emscripten_resume_main_loop = function() {
  Browser.mainLoop.resume();
}, JSEvents = {inEventHandler:0, removeAllEventListeners:function() {
  for (var a = JSEvents.eventHandlers.length - 1; 0 <= a; --a) {
    JSEvents._removeHandler(a);
  }
  JSEvents.eventHandlers = [];
  JSEvents.deferredCalls = [];
}, registerRemoveEventListeners:function() {
  JSEvents.removeEventListenersRegistered || (__ATEXIT__.push(JSEvents.removeAllEventListeners), JSEvents.removeEventListenersRegistered = !0);
}, deferredCalls:[], deferCall:function(a, b, c) {
  function d(f, h) {
    if (f.length != h.length) {
      return !1;
    }
    for (var k in f) {
      if (f[k] != h[k]) {
        return !1;
      }
    }
    return !0;
  }
  for (var e in JSEvents.deferredCalls) {
    var g = JSEvents.deferredCalls[e];
    if (g.targetFunction == a && d(g.argsList, c)) {
      return;
    }
  }
  JSEvents.deferredCalls.push({targetFunction:a, precedence:b, argsList:c});
  JSEvents.deferredCalls.sort(function(f, h) {
    return f.precedence < h.precedence;
  });
}, removeDeferredCalls:function(a) {
  for (var b = 0; b < JSEvents.deferredCalls.length; ++b) {
    JSEvents.deferredCalls[b].targetFunction == a && (JSEvents.deferredCalls.splice(b, 1), --b);
  }
}, canPerformEventHandlerRequests:function() {
  return navigator.userActivation ? navigator.userActivation.isActive : JSEvents.inEventHandler && JSEvents.currentEventHandler.allowsDeferredCalls;
}, runDeferredCalls:function() {
  if (JSEvents.canPerformEventHandlerRequests()) {
    for (var a = 0; a < JSEvents.deferredCalls.length; ++a) {
      var b = JSEvents.deferredCalls[a];
      JSEvents.deferredCalls.splice(a, 1);
      --a;
      b.targetFunction.apply(null, b.argsList);
    }
  }
}, eventHandlers:[], isInternetExplorer:function() {
  return navigator.userAgent.includes("MSIE") || 0 < navigator.appVersion.indexOf("Trident/");
}, removeAllHandlersOnTarget:function(a, b) {
  for (var c = 0; c < JSEvents.eventHandlers.length; ++c) {
    JSEvents.eventHandlers[c].target != a || b && b != JSEvents.eventHandlers[c].eventTypeString || JSEvents._removeHandler(c--);
  }
}, _removeHandler:function(a) {
  var b = JSEvents.eventHandlers[a];
  b.target.removeEventListener(b.eventTypeString, b.eventListenerFunc, b.useCapture);
  JSEvents.eventHandlers.splice(a, 1);
}, registerOrRemoveHandler:function(a) {
  if (!a.target) {
    return -4;
  }
  var b = function(c) {
    ++JSEvents.inEventHandler;
    JSEvents.currentEventHandler = a;
    JSEvents.runDeferredCalls();
    a.handlerFunc(c);
    JSEvents.runDeferredCalls();
    --JSEvents.inEventHandler;
  };
  if (a.callbackfunc) {
    a.eventListenerFunc = b, a.target.addEventListener(a.eventTypeString, b, a.useCapture), JSEvents.eventHandlers.push(a), JSEvents.registerRemoveEventListeners();
  } else {
    for (b = 0; b < JSEvents.eventHandlers.length; ++b) {
      JSEvents.eventHandlers[b].target == a.target && JSEvents.eventHandlers[b].eventTypeString == a.eventTypeString && JSEvents._removeHandler(b--);
    }
  }
  return 0;
}, getNodeNameForTarget:function(a) {
  return a ? a == window ? "#window" : a == screen ? "#screen" : a && a.nodeName ? a.nodeName : "" : "";
}, fullscreenEnabled:function() {
  return document.fullscreenEnabled || document.mozFullScreenEnabled || document.webkitFullscreenEnabled || document.msFullscreenEnabled;
}}, maybeCStringToJsString = function(a) {
  return 2 < a ? UTF8ToString(a) : a;
}, specialHTMLTargets = [0, "undefined" != typeof document ? document : 0, "undefined" != typeof window ? window : 0], findEventTarget = function(a) {
  a = maybeCStringToJsString(a);
  return specialHTMLTargets[a] || ("undefined" != typeof document ? document.querySelector(a) : void 0);
}, findCanvasEventTarget = function(a) {
  return findEventTarget(a);
}, _emscripten_set_canvas_element_size = function(a, b, c) {
  a = findCanvasEventTarget(a);
  if (!a) {
    return -4;
  }
  a.width = b;
  a.height = c;
  return 0;
}, wasmTableMirror = [], wasmTable, getWasmTableEntry = function(a) {
  var b = wasmTableMirror[a];
  b || (a >= wasmTableMirror.length && (wasmTableMirror.length = a + 1), wasmTableMirror[a] = b = wasmTable.get(a));
  return b;
}, _emscripten_set_main_loop = function(a, b, c) {
  a = getWasmTableEntry(a);
  setMainLoop(a, b, c);
}, webgl_enable_ANGLE_instanced_arrays = function(a) {
  var b = a.getExtension("ANGLE_instanced_arrays");
  if (b) {
    return a.vertexAttribDivisor = function(c, d) {
      return b.vertexAttribDivisorANGLE(c, d);
    }, a.drawArraysInstanced = function(c, d, e, g) {
      return b.drawArraysInstancedANGLE(c, d, e, g);
    }, a.drawElementsInstanced = function(c, d, e, g, f) {
      return b.drawElementsInstancedANGLE(c, d, e, g, f);
    }, 1;
  }
}, webgl_enable_OES_vertex_array_object = function(a) {
  var b = a.getExtension("OES_vertex_array_object");
  if (b) {
    return a.createVertexArray = function() {
      return b.createVertexArrayOES();
    }, a.deleteVertexArray = function(c) {
      return b.deleteVertexArrayOES(c);
    }, a.bindVertexArray = function(c) {
      return b.bindVertexArrayOES(c);
    }, a.isVertexArray = function(c) {
      return b.isVertexArrayOES(c);
    }, 1;
  }
}, webgl_enable_WEBGL_draw_buffers = function(a) {
  var b = a.getExtension("WEBGL_draw_buffers");
  if (b) {
    return a.drawBuffers = function(c, d) {
      return b.drawBuffersWEBGL(c, d);
    }, 1;
  }
}, webgl_enable_WEBGL_multi_draw = function(a) {
  return !!(a.multiDrawWebgl = a.getExtension("WEBGL_multi_draw"));
}, GL = {counter:1, buffers:[], programs:[], framebuffers:[], renderbuffers:[], textures:[], shaders:[], vaos:[], contexts:[], offscreenCanvases:{}, queries:[], byteSizeByTypeRoot:5120, byteSizeByType:[1, 1, 2, 2, 4, 4, 4, 2, 3, 4, 8], stringCache:{}, unpackAlignment:4, recordError:function(a) {
  GL.lastError || (GL.lastError = a);
}, getNewId:function(a) {
  for (var b = GL.counter++, c = a.length; c < b; c++) {
    a[c] = null;
  }
  return b;
}, MAX_TEMP_BUFFER_SIZE:2097152, numTempVertexBuffersPerSize:64, log2ceilLookup:function(a) {
  return 32 - Math.clz32(0 === a ? 0 : a - 1);
}, generateTempBuffers:function(a, b) {
  var c = GL.log2ceilLookup(GL.MAX_TEMP_BUFFER_SIZE);
  b.tempVertexBufferCounters1 = [];
  b.tempVertexBufferCounters2 = [];
  b.tempVertexBufferCounters1.length = b.tempVertexBufferCounters2.length = c + 1;
  b.tempVertexBuffers1 = [];
  b.tempVertexBuffers2 = [];
  b.tempVertexBuffers1.length = b.tempVertexBuffers2.length = c + 1;
  b.tempIndexBuffers = [];
  b.tempIndexBuffers.length = c + 1;
  for (var d = 0; d <= c; ++d) {
    b.tempIndexBuffers[d] = null;
    b.tempVertexBufferCounters1[d] = b.tempVertexBufferCounters2[d] = 0;
    var e = GL.numTempVertexBuffersPerSize;
    b.tempVertexBuffers1[d] = [];
    b.tempVertexBuffers2[d] = [];
    var g = b.tempVertexBuffers1[d], f = b.tempVertexBuffers2[d];
    g.length = f.length = e;
    for (var h = 0; h < e; ++h) {
      g[h] = f[h] = null;
    }
  }
  if (a) {
    b.tempQuadIndexBuffer = GLctx.createBuffer();
    b.GLctx.bindBuffer(34963, b.tempQuadIndexBuffer);
    a = GL.MAX_TEMP_BUFFER_SIZE >> 1;
    c = new Uint16Array(a);
    for (e = d = 0;;) {
      c[d++] = e;
      if (d >= a) {
        break;
      }
      c[d++] = e + 1;
      if (d >= a) {
        break;
      }
      c[d++] = e + 2;
      if (d >= a) {
        break;
      }
      c[d++] = e;
      if (d >= a) {
        break;
      }
      c[d++] = e + 2;
      if (d >= a) {
        break;
      }
      c[d++] = e + 3;
      if (d >= a) {
        break;
      }
      e += 4;
    }
    b.GLctx.bufferData(34963, c, 35044);
    b.GLctx.bindBuffer(34963, null);
  }
}, getTempVertexBuffer:function(a) {
  a = GL.log2ceilLookup(a);
  var b = GL.currentContext.tempVertexBuffers1[a], c = GL.currentContext.tempVertexBufferCounters1[a];
  GL.currentContext.tempVertexBufferCounters1[a] = GL.currentContext.tempVertexBufferCounters1[a] + 1 & GL.numTempVertexBuffersPerSize - 1;
  var d = b[c];
  if (d) {
    return d;
  }
  d = GLctx.getParameter(34964);
  b[c] = GLctx.createBuffer();
  GLctx.bindBuffer(34962, b[c]);
  GLctx.bufferData(34962, 1 << a, 35048);
  GLctx.bindBuffer(34962, d);
  return b[c];
}, getTempIndexBuffer:function(a) {
  a = GL.log2ceilLookup(a);
  var b = GL.currentContext.tempIndexBuffers[a];
  if (b) {
    return b;
  }
  b = GLctx.getParameter(34965);
  GL.currentContext.tempIndexBuffers[a] = GLctx.createBuffer();
  GLctx.bindBuffer(34963, GL.currentContext.tempIndexBuffers[a]);
  GLctx.bufferData(34963, 1 << a, 35048);
  GLctx.bindBuffer(34963, b);
  return GL.currentContext.tempIndexBuffers[a];
}, newRenderingFrameStarted:function() {
  if (GL.currentContext) {
    var a = GL.currentContext.tempVertexBuffers1;
    GL.currentContext.tempVertexBuffers1 = GL.currentContext.tempVertexBuffers2;
    GL.currentContext.tempVertexBuffers2 = a;
    a = GL.currentContext.tempVertexBufferCounters1;
    GL.currentContext.tempVertexBufferCounters1 = GL.currentContext.tempVertexBufferCounters2;
    GL.currentContext.tempVertexBufferCounters2 = a;
    a = GL.log2ceilLookup(GL.MAX_TEMP_BUFFER_SIZE);
    for (var b = 0; b <= a; ++b) {
      GL.currentContext.tempVertexBufferCounters1[b] = 0;
    }
  }
}, getSource:function(a, b, c, d) {
  a = "";
  for (var e = 0; e < b; ++e) {
    var g = d ? HEAP32[d + 4 * e >> 2] : -1;
    a += UTF8ToString(HEAP32[c + 4 * e >> 2], 0 > g ? void 0 : g);
  }
  return a;
}, calcBufLength:function(a, b, c, d) {
  return 0 < c ? d * c : a * GL.byteSizeByType[b - GL.byteSizeByTypeRoot] * d;
}, usedTempBuffers:[], preDrawHandleClientVertexAttribBindings:function(a) {
  GL.resetBufferBinding = !1;
  for (var b = 0; b < GL.currentContext.maxVertexAttribs; ++b) {
    var c = GL.currentContext.clientBuffers[b];
    if (c.clientside && c.enabled) {
      GL.resetBufferBinding = !0;
      var d = GL.calcBufLength(c.size, c.type, c.stride, a), e = GL.getTempVertexBuffer(d);
      GLctx.bindBuffer(34962, e);
      GLctx.bufferSubData(34962, 0, HEAPU8.subarray(c.ptr, c.ptr + d));
      c.vertexAttribPointerAdaptor.call(GLctx, b, c.size, c.type, c.normalized, c.stride, 0);
    }
  }
}, postDrawHandleClientVertexAttribBindings:function() {
  GL.resetBufferBinding && GLctx.bindBuffer(34962, GL.buffers[GLctx.currentArrayBufferBinding]);
}, createContext:function(a, b) {
  a.getContextSafariWebGL2Fixed || (a.getContextSafariWebGL2Fixed = a.getContext, a.getContext = function(d, e) {
    e = a.getContextSafariWebGL2Fixed(d, e);
    return "webgl" == d == e instanceof WebGLRenderingContext ? e : null;
  });
  var c = a.getContext("webgl", b) || a.getContext("experimental-webgl", b);
  return c ? GL.registerContext(c, b) : 0;
}, registerContext:function(a, b) {
  var c = GL.getNewId(GL.contexts), d = {handle:c, attributes:b, version:b.majorVersion, GLctx:a};
  a.canvas && (a.canvas.GLctxObject = d);
  GL.contexts[c] = d;
  ("undefined" == typeof b.enableExtensionsByDefault || b.enableExtensionsByDefault) && GL.initExtensions(d);
  d.maxVertexAttribs = d.GLctx.getParameter(34921);
  d.clientBuffers = [];
  for (a = 0; a < d.maxVertexAttribs; a++) {
    d.clientBuffers[a] = {enabled:!1, clientside:!1, size:0, type:0, normalized:0, stride:0, ptr:0, vertexAttribPointerAdaptor:null};
  }
  GL.generateTempBuffers(!1, d);
  return c;
}, makeContextCurrent:function(a) {
  GL.currentContext = GL.contexts[a];
  Module.ctx = GLctx = GL.currentContext && GL.currentContext.GLctx;
  return !(a && !GLctx);
}, getContext:function(a) {
  return GL.contexts[a];
}, deleteContext:function(a) {
  GL.currentContext === GL.contexts[a] && (GL.currentContext = null);
  "object" == typeof JSEvents && JSEvents.removeAllHandlersOnTarget(GL.contexts[a].GLctx.canvas);
  GL.contexts[a] && GL.contexts[a].GLctx.canvas && (GL.contexts[a].GLctx.canvas.GLctxObject = void 0);
  GL.contexts[a] = null;
}, initExtensions:function(a) {
  a || (a = GL.currentContext);
  if (!a.initExtensionsDone) {
    a.initExtensionsDone = !0;
    var b = a.GLctx;
    webgl_enable_ANGLE_instanced_arrays(b);
    webgl_enable_OES_vertex_array_object(b);
    webgl_enable_WEBGL_draw_buffers(b);
    b.disjointTimerQueryExt = b.getExtension("EXT_disjoint_timer_query");
    webgl_enable_WEBGL_multi_draw(b);
    (b.getSupportedExtensions() || []).forEach(function(c) {
      c.includes("lose_context") || c.includes("debug") || b.getExtension(c);
    });
  }
}, getExtensions:function() {
  var a = GLctx.getSupportedExtensions() || [];
  return a = a.concat(a.map(function(b) {
    return "GL_" + b;
  }));
}}, registerWebGlEventCallback = function(a, b, c, d, e, g, f) {
  a = {target:findEventTarget(a), eventTypeString:g, callbackfunc:d, handlerFunc:function(h) {
    h = void 0 === h ? event : h;
    getWasmTableEntry(d)(e, 0, b) && h.preventDefault();
  }, useCapture:c};
  JSEvents.registerOrRemoveHandler(a);
}, _emscripten_set_webglcontextlost_callback_on_thread = function(a, b, c, d, e) {
  registerWebGlEventCallback(a, b, c, d, 31, "webglcontextlost", e);
  return 0;
}, _emscripten_set_webglcontextrestored_callback_on_thread = function(a, b, c, d, e) {
  registerWebGlEventCallback(a, b, c, d, 32, "webglcontextrestored", e);
  return 0;
}, emscripten_webgl_power_preferences = ["default", "low-power", "high-performance"], _emscripten_webgl_do_create_context = function(a, b) {
  b >>= 2;
  b = {alpha:!!HEAP32[b + 0], depth:!!HEAP32[b + 1], stencil:!!HEAP32[b + 2], antialias:!!HEAP32[b + 3], premultipliedAlpha:!!HEAP32[b + 4], preserveDrawingBuffer:!!HEAP32[b + 5], powerPreference:emscripten_webgl_power_preferences[HEAP32[b + 6]], failIfMajorPerformanceCaveat:!!HEAP32[b + 7], majorVersion:HEAP32[b + 8], minorVersion:HEAP32[b + 9], enableExtensionsByDefault:HEAP32[b + 10], explicitSwapControl:HEAP32[b + 11], proxyContextToMainThread:HEAP32[b + 12], renderViaOffscreenBackBuffer:HEAP32[b + 
  13]};
  a = findCanvasEventTarget(a);
  return !a || b.explicitSwapControl ? 0 : GL.createContext(a, b);
}, _emscripten_webgl_create_context = _emscripten_webgl_do_create_context, _emscripten_webgl_init_context_attributes = function(a) {
  a >>= 2;
  for (var b = 0; 14 > b; ++b) {
    HEAP32[a + b] = 0;
  }
  HEAP32[a + 0] = HEAP32[a + 1] = HEAP32[a + 3] = HEAP32[a + 4] = HEAP32[a + 8] = HEAP32[a + 10] = 1;
}, _emscripten_webgl_make_context_current = function(a) {
  return GL.makeContextCurrent(a) ? 0 : -5;
};
function _fd_close(a) {
  try {
    var b = SYSCALLS.getStreamFromFD(a);
    FS.close(b);
    return 0;
  } catch (c) {
    if ("undefined" == typeof FS || "ErrnoError" !== c.name) {
      throw c;
    }
    return c.errno;
  }
}
var doReadv = function(a, b, c, d) {
  for (var e = 0, g = 0; g < c; g++) {
    var f = HEAPU32[b >> 2], h = HEAPU32[b + 4 >> 2];
    b += 8;
    f = FS.read(a, HEAP8, f, h, d);
    if (0 > f) {
      return -1;
    }
    e += f;
    if (f < h) {
      break;
    }
    "undefined" !== typeof d && (d += f);
  }
  return e;
};
function _fd_read(a, b, c, d) {
  try {
    var e = SYSCALLS.getStreamFromFD(a), g = doReadv(e, b, c);
    HEAPU32[d >> 2] = g;
    return 0;
  } catch (f) {
    if ("undefined" == typeof FS || "ErrnoError" !== f.name) {
      throw f;
    }
    return f.errno;
  }
}
var convertI32PairToI53Checked = function(a, b) {
  return b + 2097152 >>> 0 < 4194305 - !!a ? (a >>> 0) + 4294967296 * b : NaN;
};
function _fd_seek(a, b, c, d, e) {
  b = convertI32PairToI53Checked(b, c);
  try {
    if (isNaN(b)) {
      return 61;
    }
    var g = SYSCALLS.getStreamFromFD(a);
    FS.llseek(g, b, d);
    tempI64 = [g.position >>> 0, (tempDouble = g.position, 1 <= +Math.abs(tempDouble) ? 0 < tempDouble ? +Math.floor(tempDouble / 4294967296) >>> 0 : ~~+Math.ceil((tempDouble - +(~~tempDouble >>> 0)) / 4294967296) >>> 0 : 0)];
    HEAP32[e >> 2] = tempI64[0];
    HEAP32[e + 4 >> 2] = tempI64[1];
    g.getdents && 0 === b && 0 === d && (g.getdents = null);
    return 0;
  } catch (f) {
    if ("undefined" == typeof FS || "ErrnoError" !== f.name) {
      throw f;
    }
    return f.errno;
  }
}
var doWritev = function(a, b, c, d) {
  for (var e = 0, g = 0; g < c; g++) {
    var f = HEAPU32[b >> 2], h = HEAPU32[b + 4 >> 2];
    b += 8;
    f = FS.write(a, HEAP8, f, h, d);
    if (0 > f) {
      return -1;
    }
    e += f;
    "undefined" !== typeof d && (d += f);
  }
  return e;
};
function _fd_write(a, b, c, d) {
  try {
    var e = SYSCALLS.getStreamFromFD(a), g = doWritev(e, b, c);
    HEAPU32[d >> 2] = g;
    return 0;
  } catch (f) {
    if ("undefined" == typeof FS || "ErrnoError" !== f.name) {
      throw f;
    }
    return f.errno;
  }
}
function _glActiveTexture(a) {
  GLctx.activeTexture(a);
}
var _glAttachShader = function(a, b) {
  GLctx.attachShader(GL.programs[a], GL.shaders[b]);
}, _glBindBuffer = function(a, b) {
  34962 == a ? GLctx.currentArrayBufferBinding = b : 34963 == a && (GLctx.currentElementArrayBufferBinding = b);
  GLctx.bindBuffer(a, GL.buffers[b]);
}, _glBindTexture = function(a, b) {
  GLctx.bindTexture(a, GL.textures[b]);
}, _glBufferData = function(a, b, c, d) {
  GLctx.bufferData(a, c ? HEAPU8.subarray(c, c + b) : b, d);
};
function _glClear(a) {
  GLctx.clear(a);
}
function _glClearColor(a, b, c, d) {
  GLctx.clearColor(a, b, c, d);
}
var _glCompileShader = function(a) {
  GLctx.compileShader(GL.shaders[a]);
}, _glCreateProgram = function() {
  var a = GL.getNewId(GL.programs), b = GLctx.createProgram();
  b.name = a;
  b.maxUniformLength = b.maxAttributeLength = b.maxUniformBlockNameLength = 0;
  b.uniformIdCounter = 1;
  GL.programs[a] = b;
  return a;
}, _glCreateShader = function(a) {
  var b = GL.getNewId(GL.shaders);
  GL.shaders[b] = GLctx.createShader(a);
  return b;
}, _glDeleteBuffers = function(a, b) {
  for (var c = 0; c < a; c++) {
    var d = HEAP32[b + 4 * c >> 2], e = GL.buffers[d];
    e && (GLctx.deleteBuffer(e), e.name = 0, GL.buffers[d] = null, d == GLctx.currentArrayBufferBinding && (GLctx.currentArrayBufferBinding = 0), d == GLctx.currentElementArrayBufferBinding && (GLctx.currentElementArrayBufferBinding = 0));
  }
}, _glDeleteProgram = function(a) {
  if (a) {
    var b = GL.programs[a];
    b ? (GLctx.deleteProgram(b), b.name = 0, GL.programs[a] = null) : GL.recordError(1281);
  }
}, _glDeleteShader = function(a) {
  if (a) {
    var b = GL.shaders[a];
    b ? (GLctx.deleteShader(b), GL.shaders[a] = null) : GL.recordError(1281);
  }
}, _glDeleteTextures = function(a, b) {
  for (var c = 0; c < a; c++) {
    var d = HEAP32[b + 4 * c >> 2], e = GL.textures[d];
    e && (GLctx.deleteTexture(e), e.name = 0, GL.textures[d] = null);
  }
};
function _glDepthFunc(a) {
  GLctx.depthFunc(a);
}
function _glDisable(a) {
  GLctx.disable(a);
}
var _glDrawElements = function(a, b, c, d) {
  if (!GLctx.currentElementArrayBufferBinding) {
    var e = GL.calcBufLength(1, c, 0, b);
    var g = GL.getTempIndexBuffer(e);
    GLctx.bindBuffer(34963, g);
    GLctx.bufferSubData(34963, 0, HEAPU8.subarray(d, d + e));
    d = 0;
  }
  GL.preDrawHandleClientVertexAttribBindings(b);
  GLctx.drawElements(a, b, c, d);
  GL.postDrawHandleClientVertexAttribBindings(b);
  GLctx.currentElementArrayBufferBinding || GLctx.bindBuffer(34963, null);
};
function _glEnable(a) {
  GLctx.enable(a);
}
var _glEnableVertexAttribArray = function(a) {
  GL.currentContext.clientBuffers[a].enabled = !0;
  GLctx.enableVertexAttribArray(a);
}, __glGenObject = function(a, b, c, d) {
  for (var e = 0; e < a; e++) {
    var g = GLctx[c](), f = g && GL.getNewId(d);
    g ? (g.name = f, d[f] = g) : GL.recordError(1282);
    HEAP32[b + 4 * e >> 2] = f;
  }
}, _glGenBuffers = function(a, b) {
  __glGenObject(a, b, "createBuffer", GL.buffers);
}, _glGenTextures = function(a, b) {
  __glGenObject(a, b, "createTexture", GL.textures);
}, _glGetAttribLocation = function(a, b) {
  return GLctx.getAttribLocation(GL.programs[a], UTF8ToString(b));
}, _glGetError = function() {
  var a = GLctx.getError() || GL.lastError;
  GL.lastError = 0;
  return a;
}, writeI53ToI64 = function(a, b) {
  HEAPU32[a >> 2] = b;
  HEAPU32[a + 4 >> 2] = (b - HEAPU32[a >> 2]) / 4294967296;
}, emscriptenWebGLGet = function(a, b, c) {
  if (b) {
    var d = void 0;
    switch(a) {
      case 36346:
        d = 1;
        break;
      case 36344:
        0 != c && 1 != c && GL.recordError(1280);
        return;
      case 36345:
        d = 0;
        break;
      case 34466:
        var e = GLctx.getParameter(34467);
        d = e ? e.length : 0;
    }
    if (void 0 === d) {
      switch(e = GLctx.getParameter(a), typeof e) {
        case "number":
          d = e;
          break;
        case "boolean":
          d = e ? 1 : 0;
          break;
        case "string":
          GL.recordError(1280);
          return;
        case "object":
          if (null === e) {
            switch(a) {
              case 34964:
              case 35725:
              case 34965:
              case 36006:
              case 36007:
              case 32873:
              case 34229:
              case 34068:
                d = 0;
                break;
              default:
                GL.recordError(1280);
                return;
            }
          } else {
            if (e instanceof Float32Array || e instanceof Uint32Array || e instanceof Int32Array || e instanceof Array) {
              for (a = 0; a < e.length; ++a) {
                switch(c) {
                  case 0:
                    HEAP32[b + 4 * a >> 2] = e[a];
                    break;
                  case 2:
                    HEAPF32[b + 4 * a >> 2] = e[a];
                    break;
                  case 4:
                    HEAP8[b + a >> 0] = e[a] ? 1 : 0;
                }
              }
              return;
            }
            try {
              d = e.name | 0;
            } catch (g) {
              GL.recordError(1280);
              err("GL_INVALID_ENUM in glGet" + c + "v: Unknown object returned from WebGL getParameter(" + a + ")! (error: " + g + ")");
              return;
            }
          }
          break;
        default:
          GL.recordError(1280);
          err("GL_INVALID_ENUM in glGet" + c + "v: Native code calling glGet" + c + "v(" + a + ") and it returns " + e + " of type " + typeof e + "!");
          return;
      }
    }
    switch(c) {
      case 1:
        writeI53ToI64(b, d);
        break;
      case 0:
        HEAP32[b >> 2] = d;
        break;
      case 2:
        HEAPF32[b >> 2] = d;
        break;
      case 4:
        HEAP8[b >> 0] = d ? 1 : 0;
    }
  } else {
    GL.recordError(1281);
  }
}, _glGetIntegerv = function(a, b) {
  return emscriptenWebGLGet(a, b, 0);
}, _glGetProgramInfoLog = function(a, b, c, d) {
  a = GLctx.getProgramInfoLog(GL.programs[a]);
  null === a && (a = "(unknown error)");
  b = 0 < b && d ? stringToUTF8(a, d, b) : 0;
  c && (HEAP32[c >> 2] = b);
}, _glGetProgramiv = function(a, b, c) {
  if (c) {
    if (a >= GL.counter) {
      GL.recordError(1281);
    } else {
      if (a = GL.programs[a], 35716 == b) {
        a = GLctx.getProgramInfoLog(a), null === a && (a = "(unknown error)"), HEAP32[c >> 2] = a.length + 1;
      } else if (35719 == b) {
        if (!a.maxUniformLength) {
          for (b = 0; b < GLctx.getProgramParameter(a, 35718); ++b) {
            a.maxUniformLength = Math.max(a.maxUniformLength, GLctx.getActiveUniform(a, b).name.length + 1);
          }
        }
        HEAP32[c >> 2] = a.maxUniformLength;
      } else if (35722 == b) {
        if (!a.maxAttributeLength) {
          for (b = 0; b < GLctx.getProgramParameter(a, 35721); ++b) {
            a.maxAttributeLength = Math.max(a.maxAttributeLength, GLctx.getActiveAttrib(a, b).name.length + 1);
          }
        }
        HEAP32[c >> 2] = a.maxAttributeLength;
      } else if (35381 == b) {
        if (!a.maxUniformBlockNameLength) {
          for (b = 0; b < GLctx.getProgramParameter(a, 35382); ++b) {
            a.maxUniformBlockNameLength = Math.max(a.maxUniformBlockNameLength, GLctx.getActiveUniformBlockName(a, b).length + 1);
          }
        }
        HEAP32[c >> 2] = a.maxUniformBlockNameLength;
      } else {
        HEAP32[c >> 2] = GLctx.getProgramParameter(a, b);
      }
    }
  } else {
    GL.recordError(1281);
  }
}, stringToUTF8 = function(a, b, c) {
  return stringToUTF8Array(a, HEAPU8, b, c);
}, _glGetShaderInfoLog = function(a, b, c, d) {
  a = GLctx.getShaderInfoLog(GL.shaders[a]);
  null === a && (a = "(unknown error)");
  b = 0 < b && d ? stringToUTF8(a, d, b) : 0;
  c && (HEAP32[c >> 2] = b);
}, _glGetShaderiv = function(a, b, c) {
  c ? 35716 == b ? (a = GLctx.getShaderInfoLog(GL.shaders[a]), null === a && (a = "(unknown error)"), HEAP32[c >> 2] = a ? a.length + 1 : 0) : 35720 == b ? (a = GLctx.getShaderSource(GL.shaders[a]), HEAP32[c >> 2] = a ? a.length + 1 : 0) : HEAP32[c >> 2] = GLctx.getShaderParameter(GL.shaders[a], b) : GL.recordError(1281);
}, jstoi_q = function(a) {
  return parseInt(a);
}, webglGetLeftBracePos = function(a) {
  return "]" == a.slice(-1) && a.lastIndexOf("[");
}, webglPrepareUniformLocationsBeforeFirstUse = function(a) {
  var b = a.uniformLocsById, c = a.uniformSizeAndIdsByName, d;
  if (!b) {
    for (a.uniformLocsById = b = {}, a.uniformArrayNamesById = {}, d = 0; d < GLctx.getProgramParameter(a, 35718); ++d) {
      var e = GLctx.getActiveUniform(a, d);
      var g = e.name;
      e = e.size;
      var f = webglGetLeftBracePos(g);
      f = 0 < f ? g.slice(0, f) : g;
      var h = a.uniformIdCounter;
      a.uniformIdCounter += e;
      c[f] = [e, h];
      for (g = 0; g < e; ++g) {
        b[h] = g, a.uniformArrayNamesById[h++] = f;
      }
    }
  }
}, _glGetUniformLocation = function(a, b) {
  b = UTF8ToString(b);
  if (a = GL.programs[a]) {
    webglPrepareUniformLocationsBeforeFirstUse(a);
    var c = a.uniformLocsById, d = 0, e = b, g = webglGetLeftBracePos(b);
    0 < g && (d = jstoi_q(b.slice(g + 1)) >>> 0, e = b.slice(0, g));
    if ((e = a.uniformSizeAndIdsByName[e]) && d < e[0] && (d += e[1], c[d] = c[d] || GLctx.getUniformLocation(a, b))) {
      return d;
    }
  } else {
    GL.recordError(1281);
  }
  return -1;
}, _glLinkProgram = function(a) {
  a = GL.programs[a];
  GLctx.linkProgram(a);
  a.uniformLocsById = 0;
  a.uniformSizeAndIdsByName = {};
}, _glPixelStorei = function(a, b) {
  3317 == a && (GL.unpackAlignment = b);
  GLctx.pixelStorei(a, b);
}, _glShaderSource = function(a, b, c, d) {
  b = GL.getSource(a, b, c, d);
  GLctx.shaderSource(GL.shaders[a], b);
}, computeUnpackAlignedImageSize = function(a, b, c, d) {
  return b * (a * c + d - 1 & -d);
}, colorChannelsInGlTextureFormat = function(a) {
  return {5:3, 6:4, 8:2, 29502:3, 29504:4}[a - 6402] || 1;
}, heapObjectForWebGLType = function(a) {
  a -= 5120;
  return 1 == a ? HEAPU8 : 4 == a ? HEAP32 : 6 == a ? HEAPF32 : 5 == a || 28922 == a ? HEAPU32 : HEAPU16;
}, heapAccessShiftForWebGLHeap = function(a) {
  return 31 - Math.clz32(a.BYTES_PER_ELEMENT);
}, emscriptenWebGLGetTexPixelData = function(a, b, c, d, e, g) {
  a = heapObjectForWebGLType(a);
  g = heapAccessShiftForWebGLHeap(a);
  var f = 1 << g;
  b = colorChannelsInGlTextureFormat(b) * f;
  c = computeUnpackAlignedImageSize(c, d, b, GL.unpackAlignment);
  return a.subarray(e >> g, e + c >> g);
}, _glTexImage2D = function(a, b, c, d, e, g, f, h, k) {
  GLctx.texImage2D(a, b, c, d, e, g, f, h, k ? emscriptenWebGLGetTexPixelData(h, f, d, e, k, c) : null);
};
function _glTexParameteri(a, b, c) {
  GLctx.texParameteri(a, b, c);
}
var webglGetUniformLocation = function(a) {
  var b = GLctx.currentProgram;
  if (b) {
    var c = b.uniformLocsById[a];
    "number" == typeof c && (b.uniformLocsById[a] = c = GLctx.getUniformLocation(b, b.uniformArrayNamesById[a] + (0 < c ? "[" + c + "]" : "")));
    return c;
  }
  GL.recordError(1282);
}, _glUniform1f = function(a, b) {
  GLctx.uniform1f(webglGetUniformLocation(a), b);
}, _glUniform1i = function(a, b) {
  GLctx.uniform1i(webglGetUniformLocation(a), b);
}, miniTempWebGLFloatBuffers = [], _glUniformMatrix4fv = function(a, b, c, d) {
  if (18 >= b) {
    var e = miniTempWebGLFloatBuffers[16 * b - 1], g = HEAPF32;
    d >>= 2;
    for (var f = 0; f < 16 * b; f += 16) {
      var h = d + f;
      e[f] = g[h];
      e[f + 1] = g[h + 1];
      e[f + 2] = g[h + 2];
      e[f + 3] = g[h + 3];
      e[f + 4] = g[h + 4];
      e[f + 5] = g[h + 5];
      e[f + 6] = g[h + 6];
      e[f + 7] = g[h + 7];
      e[f + 8] = g[h + 8];
      e[f + 9] = g[h + 9];
      e[f + 10] = g[h + 10];
      e[f + 11] = g[h + 11];
      e[f + 12] = g[h + 12];
      e[f + 13] = g[h + 13];
      e[f + 14] = g[h + 14];
      e[f + 15] = g[h + 15];
    }
  } else {
    e = HEAPF32.subarray(d >> 2, d + 64 * b >> 2);
  }
  GLctx.uniformMatrix4fv(webglGetUniformLocation(a), !!c, e);
}, _glUseProgram = function(a) {
  a = GL.programs[a];
  GLctx.useProgram(a);
  GLctx.currentProgram = a;
}, _glVertexAttribPointer = function(a, b, c, d, e, g) {
  var f = GL.currentContext.clientBuffers[a];
  GLctx.currentArrayBufferBinding ? (f.clientside = !1, GLctx.vertexAttribPointer(a, b, c, !!d, e, g)) : (f.size = b, f.type = c, f.normalized = d, f.stride = e, f.ptr = g, f.clientside = !0, f.vertexAttribPointerAdaptor = function(h, k, l, m, n, p) {
    this.vertexAttribPointer(h, k, l, m, n, p);
  });
};
function _glViewport(a, b, c, d) {
  GLctx.viewport(a, b, c, d);
}
var getCFunc = function(a) {
  return Module["_" + a];
}, writeArrayToMemory = function(a, b) {
  HEAP8.set(a, b);
}, stringToUTF8OnStack = function(a) {
  var b = lengthBytesUTF8(a) + 1, c = stackAlloc(b);
  stringToUTF8(a, c, b);
  return c;
}, ccall = function(a, b, c, d, e) {
  e = {string:function(l) {
    var m = 0;
    null !== l && void 0 !== l && 0 !== l && (m = stringToUTF8OnStack(l));
    return m;
  }, array:function(l) {
    var m = stackAlloc(l.length);
    writeArrayToMemory(l, m);
    return m;
  }};
  a = getCFunc(a);
  var g = [], f = 0;
  if (d) {
    for (var h = 0; h < d.length; h++) {
      var k = e[c[h]];
      k ? (0 === f && (f = stackSave()), g[h] = k(d[h])) : g[h] = d[h];
    }
  }
  c = a.apply(null, g);
  return c = function(l) {
    0 !== f && stackRestore(f);
    l = "string" === b ? UTF8ToString(l) : "boolean" === b ? !!l : l;
    return l;
  }(c);
}, cwrap = function(a, b, c, d) {
  var e = !c || c.every(function(g) {
    return "number" === g || "boolean" === g;
  });
  return "string" !== b && e && !d ? getCFunc(a) : function() {
    return ccall(a, b, c, arguments, d);
  };
}, FSNode = function(a, b, c, d) {
  a || (a = this);
  this.parent = a;
  this.mount = a.mount;
  this.mounted = null;
  this.id = FS.nextInode++;
  this.name = b;
  this.mode = c;
  this.node_ops = {};
  this.stream_ops = {};
  this.rdev = d;
}, readMode = 365, writeMode = 146;
Object.defineProperties(FSNode.prototype, {read:{get:function() {
  return (this.mode & readMode) === readMode;
}, set:function(a) {
  a ? this.mode |= readMode : this.mode &= ~readMode;
}}, write:{get:function() {
  return (this.mode & writeMode) === writeMode;
}, set:function(a) {
  a ? this.mode |= writeMode : this.mode &= ~writeMode;
}}, isFolder:{get:function() {
  return FS.isDir(this.mode);
}}, isDevice:{get:function() {
  return FS.isChrdev(this.mode);
}}});
FS.FSNode = FSNode;
FS.createPreloadedFile = FS_createPreloadedFile;
FS.staticInit();
Module.FS_createPath = FS.createPath;
Module.FS_createDataFile = FS.createDataFile;
Module.FS_createPreloadedFile = FS.createPreloadedFile;
Module.FS_unlink = FS.unlink;
Module.FS_createLazyFile = FS.createLazyFile;
Module.FS_createDevice = FS.createDevice;
Module.requestFullscreen = Browser.requestFullscreen;
Module.requestAnimationFrame = Browser.requestAnimationFrame;
Module.setCanvasSize = Browser.setCanvasSize;
Module.pauseMainLoop = Browser.mainLoop.pause;
Module.resumeMainLoop = Browser.mainLoop.resume;
Module.getUserMedia = Browser.getUserMedia;
Module.createContext = Browser.createContext;
for (var preloadedImages = {}, preloadedAudios = {}, GLctx, miniTempWebGLFloatBuffersStorage = new Float32Array(288), i = 0; 288 > i; ++i) {
  miniTempWebGLFloatBuffers[i] = miniTempWebGLFloatBuffersStorage.subarray(0, i + 1);
}
var wasmImports = {P:___syscall_fcntl64, Z:___syscall_ioctl, _:___syscall_openat, ba:__emscripten_fs_load_embedded_files, a:_abort, A:_emscripten_asm_const_double, d:_emscripten_asm_const_int, $:_emscripten_date_now, r:_emscripten_get_now, aa:_emscripten_memcpy_js, w:_emscripten_pause_main_loop, X:_emscripten_resize_heap, Q:_emscripten_resume_main_loop, z:_emscripten_set_canvas_element_size, ca:_emscripten_set_main_loop, ea:_emscripten_set_webglcontextlost_callback_on_thread, da:_emscripten_set_webglcontextrestored_callback_on_thread, 
fa:_emscripten_webgl_create_context, ga:_emscripten_webgl_init_context_attributes, y:_emscripten_webgl_make_context_current, N:_fd_close, Y:_fd_read, W:_fd_seek, O:_fd_write, t:_glActiveTexture, p:_glAttachShader, f:_glBindBuffer, o:_glBindTexture, m:_glBufferData, ha:_glClear, ia:_glClearColor, J:_glCompileShader, G:_glCreateProgram, L:_glCreateShader, b:_glDeleteBuffers, l:_glDeleteProgram, c:_glDeleteShader, q:_glDeleteTextures, V:_glDepthFunc, S:_glDisable, E:_glDrawElements, M:_glEnable, h:_glEnableVertexAttribArray, 
n:_glGenBuffers, D:_glGenTextures, g:_glGetAttribLocation, j:_glGetError, R:_glGetIntegerv, v:_glGetProgramInfoLog, x:_glGetProgramiv, H:_glGetShaderInfoLog, I:_glGetShaderiv, k:_glGetUniformLocation, B:_glLinkProgram, s:_glPixelStorei, K:_glShaderSource, C:_glTexImage2D, e:_glTexParameteri, T:_glUniform1f, U:_glUniform1i, u:_glUniformMatrix4fv, F:_glUseProgram, i:_glVertexAttribPointer, ja:_glViewport}, wasmExports = createWasm(), ___wasm_call_ctors = function() {
  return (___wasm_call_ctors = wasmExports.la)();
}, _malloc = Module._malloc = function(a) {
  return (_malloc = Module._malloc = wasmExports.na)(a);
}, _free = Module._free = function(a) {
  return (_free = Module._free = wasmExports.oa)(a);
}, _stop_game = Module._stop_game = function() {
  return (_stop_game = Module._stop_game = wasmExports.pa)();
}, _restart_game = Module._restart_game = function() {
  return (_restart_game = Module._restart_game = wasmExports.qa)();
}, _get_distance = Module._get_distance = function() {
  return (_get_distance = Module._get_distance = wasmExports.ra)();
}, _set_high_score = Module._set_high_score = function(a) {
  return (_set_high_score = Module._set_high_score = wasmExports.sa)(a);
}, _set_graphics_quality = Module._set_graphics_quality = function(a) {
  return (_set_graphics_quality = Module._set_graphics_quality = wasmExports.ta)(a);
}, _set_player_skin = Module._set_player_skin = function(a, b) {
  return (_set_player_skin = Module._set_player_skin = wasmExports.ua)(a, b);
}, _start_game = Module._start_game = function() {
  return (_start_game = Module._start_game = wasmExports.va)();
}, _resize_game = Module._resize_game = function() {
  return (_resize_game = Module._resize_game = wasmExports.wa)();
}, _pause_game_loop = Module._pause_game_loop = function() {
  return (_pause_game_loop = Module._pause_game_loop = wasmExports.xa)();
}, _resume_game_loop = Module._resume_game_loop = function() {
  return (_resume_game_loop = Module._resume_game_loop = wasmExports.ya)();
}, _debug_build_enabled = Module._debug_build_enabled = function() {
  return (_debug_build_enabled = Module._debug_build_enabled = wasmExports.za)();
}, _debug_version_tap = Module._debug_version_tap = function(a) {
  return (_debug_version_tap = Module._debug_version_tap = wasmExports.Aa)(a);
}, _debug_set_enabled = Module._debug_set_enabled = function(a) {
  return (_debug_set_enabled = Module._debug_set_enabled = wasmExports.Ba)(a);
}, _debug_is_enabled = Module._debug_is_enabled = function() {
  return (_debug_is_enabled = Module._debug_is_enabled = wasmExports.Ca)();
}, _debug_select_lab = Module._debug_select_lab = function(a) {
  return (_debug_select_lab = Module._debug_select_lab = wasmExports.Da)(a);
}, _debug_get_selected_lab = Module._debug_get_selected_lab = function() {
  return (_debug_get_selected_lab = Module._debug_get_selected_lab = wasmExports.Ea)();
}, _debug_get_lab_status = Module._debug_get_lab_status = function(a) {
  return (_debug_get_lab_status = Module._debug_get_lab_status = wasmExports.Fa)(a);
}, _debug_camera_adjust = Module._debug_camera_adjust = function(a, b, c) {
  return (_debug_camera_adjust = Module._debug_camera_adjust = wasmExports.Ga)(a, b, c);
}, _debug_camera_move = Module._debug_camera_move = function(a, b) {
  return (_debug_camera_move = Module._debug_camera_move = wasmExports.Ha)(a, b);
}, _debug_world_player_move = Module._debug_world_player_move = function(a, b, c) {
  return (_debug_world_player_move = Module._debug_world_player_move = wasmExports.Ia)(a, b, c);
}, _debug_world_player_modes = Module._debug_world_player_modes = function(a, b, c) {
  return (_debug_world_player_modes = Module._debug_world_player_modes = wasmExports.Ja)(a, b, c);
}, _debug_world_player_vertical = Module._debug_world_player_vertical = function(a) {
  return (_debug_world_player_vertical = Module._debug_world_player_vertical = wasmExports.Ka)(a);
}, _debug_world_player_jump = Module._debug_world_player_jump = function() {
  return (_debug_world_player_jump = Module._debug_world_player_jump = wasmExports.La)();
}, _debug_player_mode = Module._debug_player_mode = function(a) {
  return (_debug_player_mode = Module._debug_player_mode = wasmExports.Ma)(a);
}, _debug_player_sneak = Module._debug_player_sneak = function(a) {
  return (_debug_player_sneak = Module._debug_player_sneak = wasmExports.Na)(a);
}, _debug_player_slide = Module._debug_player_slide = function(a) {
  return (_debug_player_slide = Module._debug_player_slide = wasmExports.Oa)(a);
}, _debug_player_jump = Module._debug_player_jump = function() {
  return (_debug_player_jump = Module._debug_player_jump = wasmExports.Pa)();
}, _debug_get_fps = Module._debug_get_fps = function() {
  return (_debug_get_fps = Module._debug_get_fps = wasmExports.Qa)();
}, _debug_get_frame_time_ms = Module._debug_get_frame_time_ms = function() {
  return (_debug_get_frame_time_ms = Module._debug_get_frame_time_ms = wasmExports.Ra)();
}, _debug_get_active_chunks = Module._debug_get_active_chunks = function() {
  return (_debug_get_active_chunks = Module._debug_get_active_chunks = wasmExports.Sa)();
}, _debug_get_visible_faces = Module._debug_get_visible_faces = function() {
  return (_debug_get_visible_faces = Module._debug_get_visible_faces = wasmExports.Ta)();
}, _debug_get_draw_calls = Module._debug_get_draw_calls = function() {
  return (_debug_get_draw_calls = Module._debug_get_draw_calls = wasmExports.Ua)();
}, _debug_get_memory_kb = Module._debug_get_memory_kb = function() {
  return (_debug_get_memory_kb = Module._debug_get_memory_kb = wasmExports.Va)();
}, _handle_swipe = Module._handle_swipe = function(a, b) {
  return (_handle_swipe = Module._handle_swipe = wasmExports.Wa)(a, b);
}, _trigger_sneak = Module._trigger_sneak = function() {
  return (_trigger_sneak = Module._trigger_sneak = wasmExports.Xa)();
}, ___errno_location = function() {
  return (___errno_location = wasmExports.Ya)();
}, stackSave = function() {
  return (stackSave = wasmExports.Za)();
}, stackRestore = function(a) {
  return (stackRestore = wasmExports._a)(a);
}, stackAlloc = function(a) {
  return (stackAlloc = wasmExports.$a)(a);
}, ___emscripten_embedded_file_data = Module.___emscripten_embedded_file_data = 121696;
Module.addRunDependency = addRunDependency;
Module.removeRunDependency = removeRunDependency;
Module.FS_createPath = FS.createPath;
Module.FS_createLazyFile = FS.createLazyFile;
Module.FS_createDevice = FS.createDevice;
Module.ccall = ccall;
Module.cwrap = cwrap;
Module.FS_createPreloadedFile = FS.createPreloadedFile;
Module.FS = FS;
Module.FS_createDataFile = FS.createDataFile;
Module.FS_unlink = FS.unlink;
var calledRun;
dependenciesFulfilled = function runCaller() {
  calledRun || run();
  calledRun || (dependenciesFulfilled = runCaller);
};
function run() {
  function a() {
    if (!calledRun && (calledRun = !0, Module.calledRun = !0, !ABORT)) {
      initRuntime();
      if (Module.onRuntimeInitialized) {
        Module.onRuntimeInitialized();
      }
      postRun();
    }
  }
  0 < runDependencies || (preRun(), 0 < runDependencies || (Module.setStatus ? (Module.setStatus("Running..."), setTimeout(function() {
    setTimeout(function() {
      Module.setStatus("");
    }, 1);
    a();
  }, 1)) : a()));
}
if (Module.preInit) {
  for ("function" == typeof Module.preInit && (Module.preInit = [Module.preInit]); 0 < Module.preInit.length;) {
    Module.preInit.pop()();
  }
}
run();

