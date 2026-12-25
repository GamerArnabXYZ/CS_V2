// Compact, preview-first experimental Debug Lab UI.
(function () {
    'use strict';
    var params = new URLSearchParams(window.location.search);
    if (params.get('debug') !== '1') return;

    window.Module = window.Module || {};
    var Module = window.Module;
    var originalReady = Module.onRuntimeInitialized;
    Module.onRuntimeInitialized = function () {
        if (typeof originalReady === 'function') originalReady();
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
        panel.style.cssText = [
            'position:fixed','z-index:99999','inset:0','width:100vw',
            'height:100vh','height:100dvh','box-sizing:border-box',
            'display:flex','flex-direction:column','justify-content:space-between',
            'padding:calc(9px + env(safe-area-inset-top)) max(10px,env(safe-area-inset-right)) calc(9px + env(safe-area-inset-bottom)) max(10px,env(safe-area-inset-left))',
            'overflow:hidden','background:transparent','border:0','color:#fff',
            'font:12px monospace','pointer-events:none'
        ].join(';');

        var hiddenUi = ['#ui', '#dist-bar-wrap', '#biome-toast', '#game-over'];
        var previousDisplay = hiddenUi.map(function (selector) {
            var element = document.querySelector(selector);
            if (!element) return null;
            var display = element.style.display;
            element.style.display = 'none';
            return { element: element, display: display };
        });

        var card = 'background:rgba(12,18,14,.91);border:1px solid rgba(190,210,180,.65);border-radius:8px;box-shadow:0 3px 12px #0008;';
        var button = 'min-height:34px;padding:6px 10px;background:#263329;color:#fff;border:1px solid #9bad92;border-radius:6px;font:10px monospace;white-space:nowrap;pointer-events:auto;';
        panel.innerHTML =
            '<div id="cs-debug-top" style="display:flex;align-items:center;gap:7px;padding:6px 7px;' + card + 'pointer-events:auto;">' +
              '<strong style="flex:1;color:#ffff55;font-size:12px;letter-spacing:.5px">CRAFTSPRINT // DEBUG</strong>' +
              '<span id="cs-debug-selected" style="max-width:34vw;overflow:hidden;text-overflow:ellipsis;white-space:nowrap;color:#d9e7d2">VOXEL LAB</span>' +
              '<button id="cs-debug-close" style="' + button + 'min-width:36px">✕</button>' +
            '</div>' +
            '<div id="cs-debug-dock" style="align-self:stretch;padding:7px 9px;' + card + 'pointer-events:auto;">' +
              '<div style="display:flex;align-items:center;gap:8px">' +
                '<div id="cs-debug-compact" style="flex:1;color:#fff;font-size:10px;line-height:1.5">FPS -- · CHUNKS -- · FACES --</div>' +
                '<button id="cs-debug-toggle" style="' + button + '">DETAILS +</button>' +
              '</div>' +
              '<div id="cs-debug-details" style="display:none;margin-top:7px">' +
                '<div id="cs-debug-stats" style="white-space:pre-line;line-height:1.55;color:#e5eee2;font-size:10px">FPS: -- · Frame: -- ms\nChunks: -- · Faces: --\nBatches: -- · Mesh: -- KB</div>' +
                '<div id="cs-debug-hint" style="margin-top:5px;padding:6px;background:#202a20;border-radius:5px;color:#eee;line-height:1.4">4 generated terrain chunks are active. Drag to rotate; pinch to zoom.</div>' +
                '<div id="cs-debug-list" style="display:flex;gap:5px;overflow-x:auto;padding:7px 0 2px;scrollbar-width:thin"></div>' +
              '</div>' +
            '</div>';
        document.body.appendChild(panel);

        var details = panel.querySelector('#cs-debug-details');
        var toggle = panel.querySelector('#cs-debug-toggle');
        toggle.addEventListener('click', function () {
            var expanded = details.style.display !== 'block';
            details.style.display = expanded ? 'block' : 'none';
            toggle.textContent = expanded ? 'LESS −' : 'DETAILS +';
        });

        var list = panel.querySelector('#cs-debug-list');
        names.forEach(function (name, index) {
            var chip = document.createElement('button');
            chip.type = 'button';
            chip.textContent = name.replace(' Lab', '') + ' · ' + states[index];
            chip.style.cssText = button + (index === 0 ? 'border-color:#ffff55;color:#ffff9a;' : '');
            chip.addEventListener('click', function () {
                if (typeof Module._debug_select_lab === 'function' &&
                    Module._debug_select_lab(index) === 0) return;
                panel.querySelector('#cs-debug-selected').textContent = name.toUpperCase();
                panel.querySelector('#cs-debug-hint').textContent = index === 0
                    ? 'SCENE ACTIVE · 4 generated terrain chunks. Drag to rotate; pinch to zoom.'
                    : 'PLACEHOLDER · No visual test scene is implemented for this lab yet.';
                Array.prototype.forEach.call(list.children, function (item, i) {
                    item.style.borderColor = i === index ? '#ffff55' : '#9bad92';
                    item.style.color = i === index ? '#ffff9a' : '#fff';
                });
            });
            list.appendChild(chip);
        });

        // The overlay ignores preview touches; the canvas receives drag and pinch gestures.
        var canvas = document.querySelector('#canvas');
        var oldCanvasStyles = canvas ? { display: canvas.style.display, position: canvas.style.position, inset: canvas.style.inset, width: canvas.style.width, height: canvas.style.height, zIndex: canvas.style.zIndex, touchAction: canvas.style.touchAction } : null;
        if (canvas) {
            canvas.style.display = 'block';
            canvas.style.position = 'fixed';
            canvas.style.inset = '0';
            canvas.style.width = '100vw';
            canvas.style.height = '100vh';
            canvas.style.zIndex = '99998';
            canvas.style.touchAction = 'none';
        }
        var pointers = new Map();
        var previousDistance = 0;
        if (canvas) {
            canvas.style.touchAction = 'none';
            canvas.addEventListener('pointerdown', onPointerDown);
            canvas.addEventListener('pointermove', onPointerMove);
            canvas.addEventListener('pointerup', onPointerEnd);
            canvas.addEventListener('pointercancel', onPointerEnd);
        }
        function onPointerDown(event) {
            pointers.set(event.pointerId, { x: event.clientX, y: event.clientY });
            if (canvas.setPointerCapture) canvas.setPointerCapture(event.pointerId);
            if (pointers.size === 2) previousDistance = pointerDistance();
        }
        function pointerDistance() {
            var points = Array.from(pointers.values());
            if (points.length < 2) return 0;
            return Math.hypot(points[0].x - points[1].x, points[0].y - points[1].y);
        }
        function onPointerMove(event) {
            if (!pointers.has(event.pointerId)) return;
            var previous = pointers.get(event.pointerId);
            pointers.set(event.pointerId, { x: event.clientX, y: event.clientY });
            if (pointers.size >= 2) {
                var distance = pointerDistance();
                if (previousDistance > 0 && distance > 0 &&
                    typeof Module._debug_camera_adjust === 'function') {
                    Module._debug_camera_adjust(0, 0, (previousDistance - distance) * 0.002);
                }
                previousDistance = distance;
            } else if (typeof Module._debug_camera_adjust === 'function') {
                Module._debug_camera_adjust((event.clientX - previous.x) * 0.008,
                    -(event.clientY - previous.y) * 0.006, 0);
            }
            event.preventDefault();
        }
        function onPointerEnd(event) {
            pointers.delete(event.pointerId);
            previousDistance = pointers.size === 2 ? pointerDistance() : 0;
        }

        panel.querySelector('#cs-debug-close').addEventListener('click', function () {
            if (typeof Module._debug_set_enabled === 'function') Module._debug_set_enabled(0);
            if (canvas) {
                canvas.removeEventListener('pointerdown', onPointerDown);
                canvas.removeEventListener('pointermove', onPointerMove);
                canvas.removeEventListener('pointerup', onPointerEnd);
                canvas.removeEventListener('pointercancel', onPointerEnd);
                if (oldCanvasStyles) Object.keys(oldCanvasStyles).forEach(function (key) { canvas.style[key] = oldCanvasStyles[key]; });
            }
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
            panel.querySelector('#cs-debug-compact').textContent =
                'FPS ' + fps.toFixed(0) + ' · CHUNKS ' + chunks + ' · FACES ' + faces;
            panel.querySelector('#cs-debug-stats').textContent =
                'FPS: ' + fps.toFixed(1) + ' · Frame: ' + ms.toFixed(2) + ' ms\n' +
                'Chunks: ' + chunks + ' · Faces: ' + faces + '\n' +
                'Batches: ' + batches + ' · Mesh: ' + memory + ' KB';
        }, 500);
    }
})();
