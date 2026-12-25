// CraftSprint experimental Debug Lab UI. Loaded only on game.html.
(function () {
    'use strict';
    var params = new URLSearchParams(window.location.search);
    if (params.get('debug') !== '1') return;

    // Install the callback before the async Emscripten bundle initializes.
    window.Module = window.Module || {};
    var Module = window.Module;
    var originalReady = Module.onRuntimeInitialized;
    Module.onRuntimeInitialized = function () {
        if (typeof originalReady === 'function') originalReady();
        // The Wasm export is available only after runtime initialization.
        if (typeof Module._debug_build_enabled !== 'function' ||
            Module._debug_build_enabled() !== 1) return;
        window.setTimeout(openDebugLab, 0);
    };

    function openDebugLab() {
        if (typeof Module._debug_set_enabled !== 'function') return;
        Module._debug_set_enabled(1);

        var names = ['Voxel Lab', 'World Lab', 'Nature Lab', 'Render Lab',
            'Player Lab', 'UI Lab', 'Performance Lab', 'Feature Sandbox'];
        var states = ['PARTIAL', 'PARTIAL', 'NOT READY', 'PARTIAL',
            'PARTIAL', 'PARTIAL', 'PARTIAL', 'NOT READY'];
        var panel = document.createElement('section');
        panel.id = 'craftsprint-debug-lab';
        panel.style.cssText = 'position:fixed;z-index:99999;inset:0;width:100vw;height:100vh;height:100dvh;box-sizing:border-box;overflow:auto;padding:18px max(16px,env(safe-area-inset-right)) 18px max(16px,env(safe-area-inset-left));background:#101610;border:0;box-shadow:none;color:#fff;font:12px monospace;touch-action:pan-y;';
        var hiddenUi = ['#ui', '#dist-bar-wrap', '#biome-toast', '#game-over'];
        var previousDisplay = hiddenUi.map(function (selector) {
            var element = document.querySelector(selector);
            if (!element) return null;
            var display = element.style.display;
            element.style.display = 'none';
            return { element: element, display: display };
        });
        panel.innerHTML = '<h3 style="margin:0 0 8px;color:#ffff55">CRAFTSPRINT // DEBUG LAB</h3><div id="cs-debug-selection" style="margin-bottom:6px;color:#ffff55">Selected: Voxel Lab [PARTIAL]</div><div id="cs-debug-hint" style="margin-bottom:10px;padding:8px;background:#202a20;color:#eee;line-height:1.5">4 generated terrain chunks are active. Rotate and zoom to inspect them.</div><div id="cs-debug-stats" style="margin-bottom:10px;line-height:1.6;white-space:pre-line">FPS: -- · Frame: -- ms<br>Chunks: -- · Faces: --<br>Batches: -- · Mesh: -- KB</div><div id="cs-debug-camera" style="display:flex;gap:6px;margin:8px 0"><button data-yaw="-0.22">⟲ Rotate</button><button data-yaw="0.22">Rotate ⟳</button><button data-zoom="-0.15">− Zoom</button><button data-zoom="0.15">+ Zoom</button></div><div id="cs-debug-list"></div><button id="cs-debug-close" style="width:100%;min-height:42px;margin-top:10px">Close Debug Lab</button>';
        document.body.appendChild(panel);

        var previewTouch = document.createElement('div');
        previewTouch.id = 'cs-debug-preview-touch';
        previewTouch.style.cssText = 'position:fixed;z-index:100000;left:0;right:0;top:54px;height:42vh;touch-action:none;background:transparent;';
        panel.appendChild(previewTouch);
        var lastPointerX = 0, lastPointerY = 0, lastPinchDistance = 0;
        var activePointers = new Map();
        function applyCamera(yaw, pitch, zoom) {
            if (typeof Module._debug_camera_adjust === 'function')
                Module._debug_camera_adjust(yaw, pitch, zoom);
        }
        function pointerDistance() {
            var points = Array.from(activePointers.values());
            if (points.length < 2) return 0;
            var dx = points[0].x - points[1].x, dy = points[0].y - points[1].y;
            return Math.sqrt(dx * dx + dy * dy);
        }
        previewTouch.addEventListener('pointerdown', function (event) {
            if (Number(Module._debug_get_selected_lab ? Module._debug_get_selected_lab() : 0) !== 0) return;
            previewTouch.setPointerCapture(event.pointerId);
            activePointers.set(event.pointerId, {x:event.clientX,y:event.clientY});
            lastPointerX = event.clientX; lastPointerY = event.clientY;
            lastPinchDistance = pointerDistance();
            event.preventDefault();
        });
        previewTouch.addEventListener('pointermove', function (event) {
            if (!activePointers.has(event.pointerId)) return;
            var previous = activePointers.get(event.pointerId);
            activePointers.set(event.pointerId, {x:event.clientX,y:event.clientY});
            if (activePointers.size >= 2) {
                var distance = pointerDistance();
                if (lastPinchDistance > 0 && distance > 0)
                    applyCamera(0, 0, (lastPinchDistance - distance) * 0.003);
                lastPinchDistance = distance;
            } else {
                applyCamera((event.clientX - previous.x) * 0.008,
                    -(event.clientY - previous.y) * 0.006, 0);
            }
            event.preventDefault();
        });
        function releasePointer(event) {
            activePointers.delete(event.pointerId);
            lastPinchDistance = pointerDistance();
        }
        previewTouch.addEventListener('pointerup', releasePointer);
        previewTouch.addEventListener('pointercancel', releasePointer);

        panel.querySelectorAll('#cs-debug-camera button').forEach(function (button) {
            button.style.cssText = 'flex:1;min-height:40px;background:#343d34;color:white;border:2px solid #aaa;font:11px monospace;';
            button.addEventListener('click', function () {
                if (typeof Module._debug_camera_adjust !== 'function') return;
                Module._debug_camera_adjust(Number(button.getAttribute('data-yaw') || 0), 0,
                    Number(button.getAttribute('data-zoom') || 0));
            });
        });
        var list = panel.querySelector('#cs-debug-list');
        names.forEach(function (name, index) {
            var button = document.createElement('button');
            button.type = 'button';
            button.textContent = name + ' [' + states[index] + ']';
            button.style.cssText = 'display:block;width:100%;min-height:42px;margin:5px 0;background:#343d34;color:white;border:2px solid #aaa;font:11px monospace;';
            button.addEventListener('click', function () {
                if (typeof Module._debug_select_lab === 'function') Module._debug_select_lab(index);
                panel.querySelector('#cs-debug-selection').textContent = 'Selected: ' + name + ' [' + states[index] + ']';
                panel.querySelector('#cs-debug-hint').textContent = index === 0
                    ? '4 generated terrain chunks are active. Rotate and zoom to inspect them.'
                    : 'No visual test scene is implemented for this lab yet. This selection is a placeholder.';
                panel.querySelector('#cs-debug-camera').style.display = index === 0 ? 'flex' : 'none';
            });
            list.appendChild(button);
        });

        panel.querySelector('#cs-debug-close').addEventListener('click', function () {
            if (typeof Module._debug_set_enabled === 'function') Module._debug_set_enabled(0);
            panel.remove();
            previousDisplay.forEach(function (entry) {
                if (entry) entry.element.style.display = entry.display;
            });
            var url = new URL(window.location.href);
            url.searchParams.delete('debug');
            window.history.replaceState({}, '', url.pathname + url.search + url.hash);
        });

        var statsTimer = window.setInterval(function () {
            if (!panel.isConnected) {
                window.clearInterval(statsTimer);
                return;
            }
            var fps = typeof Module._debug_get_fps === 'function' ? Module._debug_get_fps() : 0;
            var ms = typeof Module._debug_get_frame_time_ms === 'function' ? Module._debug_get_frame_time_ms() : 0;
            var chunks = typeof Module._debug_get_active_chunks === 'function' ? Module._debug_get_active_chunks() : 0;
            var faces = typeof Module._debug_get_visible_faces === 'function' ? Module._debug_get_visible_faces() : 0;
            var batches = typeof Module._debug_get_draw_calls === 'function' ? Module._debug_get_draw_calls() : 0;
            var memory = typeof Module._debug_get_memory_kb === 'function' ? Module._debug_get_memory_kb() : 0;
            panel.querySelector('#cs-debug-stats').textContent =
                'FPS: ' + fps.toFixed(1) + ' · Frame: ' + ms.toFixed(2) + ' ms\n' +
                'Chunks: ' + chunks + ' · Faces: ' + faces + '\n' +
                'Batches: ' + batches + ' · Mesh: ' + memory + ' KB';
        }, 500);
    }
})();
