// CraftSprint.IO — main.js v3.1.7 (Lifecycle, Storage & Canvas Fixes)
'use strict';

// Storage can be unavailable in private/restricted browser contexts.
function readStorageInt(key, fallback) {
    try {
        var value = window.localStorage.getItem('cs_' + key);
        if (value === null || value === '') return fallback;
        var parsed = Number.parseInt(value, 10);
        return Number.isFinite(parsed) ? parsed : fallback;
    } catch (e) {
        return fallback;
    }
}

function writeStorage(key, value) {
    try {
        window.localStorage.setItem('cs_' + key, String(value));
        return true;
    } catch (e) {
        return false;
    }
}

var Module = {
    canvas: (function() {
        var c = document.getElementById('canvas');
        if (!c) console.warn("Game canvas not found (expected on game page)");
        return c;
    })(),
    onRuntimeInitialized: function() {
        if (typeof Module._set_high_score === 'function')
            Module._set_high_score(readStorageInt('best', 0));
        if (typeof Module._start_game === 'function') Module._start_game();
        if (typeof Module._set_graphics_quality === 'function')
            Module._set_graphics_quality(readStorageInt('gfx-quality', 3));
    }
};

// Apply an external PNG skin without reloading the player GLB or mesh buffers.
function setPlayerSkinPng(pngBytes) {
    if (!pngBytes || !pngBytes.length || typeof Module._set_player_skin !== 'function' ||
        typeof Module._malloc !== 'function' || typeof Module._free !== 'function') return false;
    var ptr = Module._malloc(pngBytes.length);
    if (!ptr) return false;
    try {
        Module.HEAPU8.set(pngBytes, ptr);
        return Module._set_player_skin(ptr, pngBytes.length) === 1;
    } finally {
        Module._free(ptr);
    }
}

// ── State ───────────────────────────────────────────────────────
var startX = 0, startY = 0;
var isGameOver = false;
var lastBiome = null;
var bestScore = readStorageInt('best', 0);

var BIOME_NAMES = { 0:'🌿 Plains', 1:'🌵 Desert', 2:'🔥 Nether', 3:'❄ Snowy' };
var DEATH_MSGS = [
    "Steve was blown up by TNT", "Steve tried to swim in lava",
    "Steve fell from a high place", "Steve was slain by a Creeper",
    "Steve burned to a crisp", "Steve hit the ground too hard"
];

// ── Restart / Stop ──────────────────────────────────────────────
function doRestart() {
    isGameOver = false;
    if (document.getElementById('game-over')) document.getElementById('game-over').style.display = 'none';
    if (document.getElementById('combo-display')) document.getElementById('combo-display').style.display = 'none';
    if (document.getElementById('dist-bar')) document.getElementById('dist-bar').style.width = '0%';
    if (typeof Module._restart_game === 'function') Module._restart_game();
}

function doStop() {
    if (typeof Module._stop_game === 'function') Module._stop_game();
}

document.addEventListener('visibilitychange', function() {
    // Backgrounding pauses rendering and simulation; it must not stop/reset the current run.
    if (document.hidden) {
        if (typeof Module._pause_game_loop === 'function') Module._pause_game_loop();
    } else {
        if (typeof Module._resume_game_loop === 'function') Module._resume_game_loop();
    }
});

// Recalculate the WebGL drawing buffer and projection after rotation or viewport changes.
window.addEventListener('resize', function() {
    if (typeof Module._resize_game === 'function') Module._resize_game();
}, { passive: true });

// ── Touch input ─────────────────────────────────────────────────
var activeTouchId = null;
var touchStartAt = 0;

document.addEventListener('touchstart', function(e) {
    // Swipe gestures belong to the game page; menu pages must keep native touch scrolling.
    if (!Module.canvas) return;
    if (e.target.tagName === 'INPUT') return;
    if (isGameOver) return;
    if (e.target.tagName === 'BUTTON' || e.target.tagName === 'A') return;
    // Track only the first finger; extra fingers must not replace its origin.
    if (activeTouchId !== null || e.changedTouches.length === 0) return;

    var t = e.changedTouches[0];
    activeTouchId = t.identifier;
    touchStartAt = Date.now();
    startX = t.clientX;
    startY = t.clientY;
    e.preventDefault();
}, { passive: false });

document.addEventListener('touchend', function(e) {
    if (activeTouchId === null) return;

    var t = null;
    for (var i = 0; i < e.changedTouches.length; i++) {
        if (e.changedTouches[i].identifier === activeTouchId) {
            t = e.changedTouches[i];
            break;
        }
    }
    // A secondary finger ending must not trigger or clear the active gesture.
    if (!t) return;

    activeTouchId = null;
    if (isGameOver) return;
    if (e.target.tagName === 'INPUT') return;
    if (e.target.tagName === 'BUTTON' || e.target.tagName === 'A') return;

    var dx = t.clientX - startX;
    var dy = startY - t.clientY;
    var heldMs = Date.now() - touchStartAt;

    if (Math.abs(dx) < 20 && Math.abs(dy) < 20) {
        if (heldMs >= 450 && typeof Module._trigger_sneak === 'function')
            Module._trigger_sneak();
        else if (typeof Module._handle_swipe === 'function')
            Module._handle_swipe(0, 0);
        e.preventDefault();
        return;
    }

    var sens = Math.max(0, Math.min(100, readStorageInt('sensitivity', 50)));
    var mult = 0.2 + (sens / 100) * 1.8;
    var scaledDx = dx * mult, scaledDy = dy * mult;

    // Low sensitivity should ignore tiny swipes, not reinterpret them as taps.
    if (Math.abs(scaledDx) >= 20 || Math.abs(scaledDy) >= 20) {
        if (typeof Module._handle_swipe === 'function') Module._handle_swipe(scaledDx, scaledDy);
    }
    e.preventDefault();
}, { passive: false });

document.addEventListener('touchcancel', function(e) {
    if (activeTouchId === null) return;
    for (var i = 0; i < e.changedTouches.length; i++) {
        if (e.changedTouches[i].identifier === activeTouchId) {
            activeTouchId = null;
            break;
        }
    }
}, { passive: true });

// ── Keyboard ───────────────────────────────────────────────────
document.addEventListener('keydown', function(e) {
    if (isGameOver) return;
    if (e.code === 'ShiftLeft' || e.code === 'ShiftRight') {
        if (typeof Module._trigger_sneak === 'function') {
            e.preventDefault();
            Module._trigger_sneak();
        }
        return;
    }
    var map = { ArrowLeft:[-200,0], ArrowRight:[200,0], ArrowUp:[0,200], ArrowDown:[0,-200],
                KeyA:[-200,0], KeyD:[200,0], KeyW:[0,200], KeyS:[0,-200] };
    var v = map[e.code];
    if (v && typeof Module._handle_swipe === 'function') {
        e.preventDefault();
        Module._handle_swipe(v[0], v[1]);
    }
});

// ── UI Sync ────────────────────────────────────────────────────
function updateUI(score, gameOverInt, combo, highScore, distance) {
    var scoreEl = document.getElementById('score');
    if (scoreEl) scoreEl.textContent = 'Score: ' + score;

    var comboEl = document.getElementById('combo-display');
    if (comboEl) {
        if (combo > 1) { comboEl.style.display = 'block'; comboEl.textContent = '×' + combo + ' COMBO'; }
        else { comboEl.style.display = 'none'; }
    }

    var dist = Number.isFinite(distance) ? distance : 0;
    var biomeIdx = 0;
    if (dist > 2000) biomeIdx = 2;
    else if (dist > 1000) biomeIdx = 3;
    else if (dist > 400) biomeIdx = 1;

    var biomeName = BIOME_NAMES[biomeIdx] || '🌿 Plains';
    var biomeEl = document.getElementById('biome-display');
    if (biomeEl) biomeEl.textContent = biomeName;
    if (lastBiome !== null && biomeName !== lastBiome) {
        var toast = document.getElementById('biome-toast');
        if (toast) {
            toast.textContent = 'Entering ' + biomeName + '!';
            toast.style.display = 'block';
            setTimeout(function() { toast.style.display = 'none'; }, 2500);
        }
    }
    lastBiome = biomeName;

    var bar = document.getElementById('dist-bar');
    if (bar) bar.style.width = Math.max(0, Math.min((dist / 2500) * 100, 100)) + '%';

    if (gameOverInt && !isGameOver) {
        isGameOver = true;
        var isNewBest = score > bestScore;
        if (isNewBest) {
            bestScore = score;
            writeStorage('best', score);
        }
        if (document.getElementById('death-msg'))
            document.getElementById('death-msg').textContent = DEATH_MSGS[Math.floor(Math.random() * DEATH_MSGS.length)];
        if (document.getElementById('final-score'))
            document.getElementById('final-score').textContent = 'Score: ' + score;
        if (document.getElementById('high-score-display'))
            document.getElementById('high-score-display').textContent = isNewBest ? '🏆 New Best!' : 'Best: ' + bestScore;
        if (document.getElementById('game-over'))
            document.getElementById('game-over').style.display = 'flex';
    }
}

// ── Global Appliers ────────────────────────────────────────────
window.applyDark = function(v) {
    var value = Number(v);
    if (!Number.isFinite(value)) value = 45;
    var opacity = (Math.max(0, Math.min(100, value)) / 100).toFixed(2);
    document.documentElement.style.setProperty('--bg-opacity', opacity);
    var overlays = document.querySelectorAll('.full-screen');
    overlays.forEach(function(el) { el.style.backgroundColor = 'rgba(0,0,0,' + opacity + ')'; });
};

// ── Sequential Panorama Animation ─────────────────────────────
function initPanorama() {
    var canvas = document.getElementById('menu-canvas');
    // Apply the saved overlay even when the menu canvas is missing or unavailable.
    window.applyDark(readStorageInt('bg-darkness', 45));
    if (!canvas) return;

    var ctx = canvas.getContext('2d');
    if (!ctx) return;

    var p1 = new Image(), p2 = new Image();
    var l1 = false, l2 = false;
    var offset = 0;
    var frameId = null;
    var canvasWidth = 0, canvasHeight = 0;

    p1.onload = function() { l1 = true; };
    p2.onload = function() { l2 = true; };
    p1.onerror = function() { console.error('Panorama image 1 failed to load'); };
    p2.onerror = function() { console.error('Panorama image 2 failed to load'); };
    p1.src = 'assets/panorama_bg.jpg';
    p2.src = 'assets/panorama_bg1.jpg';

    function resizeCanvasIfNeeded() {
        var w = Math.max(1, window.innerWidth);
        var h = Math.max(1, window.innerHeight);
        // Assigning canvas dimensions resets its drawing buffer; do it only on actual resize.
        if (w !== canvasWidth || h !== canvasHeight) {
            canvas.width = w;
            canvas.height = h;
            canvasWidth = w;
            canvasHeight = h;
        }
    }

    function drawFrame() {
        frameId = null;
        if (document.hidden) return;

        resizeCanvasIfNeeded();
        if (l1 && l2) {
            var vw = canvasWidth, vh = canvasHeight;
            var s1 = vh / p1.height, s2 = vh / p2.height;
            var w1 = p1.width * s1, w2 = p2.width * s2;
            var totalW = w1 + w2;
            offset = (offset + 0.8) % totalW;

            var x = -offset;
            ctx.clearRect(0, 0, vw, vh);
            while (x < vw) {
                if (x + w1 > 0) ctx.drawImage(p1, x, 0, w1, vh);
                x += w1;
                if (x < vw && x + w2 > 0) ctx.drawImage(p2, x, 0, w2, vh);
                x += w2;
            }
        }
        frameId = window.requestAnimationFrame(drawFrame);
    }

    function startLoop() {
        if (frameId === null && !document.hidden)
            frameId = window.requestAnimationFrame(drawFrame);
    }

    function stopLoop() {
        if (frameId !== null) {
            window.cancelAnimationFrame(frameId);
            frameId = null;
        }
    }

    window.addEventListener('resize', resizeCanvasIfNeeded, { passive: true });
    document.addEventListener('visibilitychange', function() {
        if (document.hidden) stopLoop();
        else startLoop();
    });

    startLoop();
}

if (document.readyState === 'loading') document.addEventListener('DOMContentLoaded', initPanorama);
else initPanorama();
