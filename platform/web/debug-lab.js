// Minecraft F3-inspired four-corner Debug HUD. Loaded only on game.html.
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
            'pointer-events:none','overflow:hidden','background:transparent',
            'color:#fff','font:10px monospace',
            'padding:calc(8px + env(safe-area-inset-top)) max(8px,env(safe-area-inset-right)) calc(10px + env(safe-area-inset-bottom)) max(8px,env(safe-area-inset-left))'
        ].join(';');

        var hiddenUi = ['#ui', '#dist-bar-wrap', '#biome-toast', '#game-over'];
        var previousDisplay = hiddenUi.map(function (selector) {
            var element = document.querySelector(selector);
            if (!element) return null;
            var display = element.style.display;
            element.style.display = 'none';
            return { element: element, display: display };
        });

        var card = 'box-sizing:border-box;padding:7px 8px;background:rgba(12,18,14,.72);border:1px solid rgba(190,210,180,.48);border-radius:7px;box-shadow:0 2px 8px #0006;backdrop-filter:blur(2px);pointer-events:auto;';
        var button = 'min-height:32px;padding:5px 8px;background:rgba(38,51,41,.94);color:#fff;border:1px solid #9bad92;border-radius:5px;font:10px monospace;pointer-events:auto;';
        var corner = 'position:absolute;max-width:min(46vw,190px);';
        panel.innerHTML =
            '<div id="cs-debug-stats-panel" style="' + corner + 'top:8px;left:8px;' + card + '">' +
              '<div style="color:#ffff70;font-weight:bold;margin-bottom:4px">CRAFTSPRINT // DEBUG</div>' +
              '<div id="cs-debug-stats" style="line-height:1.55;white-space:pre-line">FPS: --\nFrame: -- ms\nDraw calls: --</div>' +
            '</div>' +
            '<div id="cs-debug-scene-panel" style="' + corner + 'top:8px;right:8px;' + card + '">' +
              '<button id="cs-debug-scene-toggle" aria-expanded="false" style="' + button + 'width:100%;text-align:left"><span id="cs-debug-scene-name">SCENE: VOXEL LAB</span> <span id="cs-debug-scene-arrow">▾</span></button>' +
              '<div id="cs-debug-scene-options" style="display:none;margin-top:5px;max-height:52vh;overflow:auto;pointer-events:auto">' +
                '<div id="cs-debug-scene-list"></div>' +
                '<div id="cs-debug-scene-status" style="margin-top:5px;color:#e6efdc;line-height:1.35">PARTIAL · scene active</div>' +
              '</div>' +
              '<button id="cs-debug-close" style="' + button + 'width:100%;margin-top:5px">CLOSE HUD ✕</button>' +
            '</div>' +
            '<div id="cs-debug-world-panel" style="' + corner + 'bottom:10px;left:8px;' + card + '">' +
              '<div style="color:#ffff70;font-weight:bold;margin-bottom:4px">WORLD INFO</div>' +
              '<div id="cs-debug-world" style="line-height:1.55;white-space:pre-line">Chunks: --\nFaces: --\nMesh: -- KB</div>' +
            '</div>' +
            '<div id="cs-debug-camera-panel" style="' + corner + 'bottom:10px;right:8px;' + card + '">' +
              '<div style="color:#ffff70;font-weight:bold;margin-bottom:5px">CAMERA</div>' +
              '<div style="display:flex;gap:5px">' +
                '<button id="cs-debug-zoom-out" style="' + button + '">−</button>' +
                '<button id="cs-debug-zoom-in" style="' + button + '">+</button>' +
              '</div>' +
              '<div id="cs-debug-world-controls" style="display:none;flex-direction:column;gap:4px;margin-top:6px">' +
                '<div style="display:flex;gap:4px">' +
                  '<button id="cs-debug-jump" style="' + button + '">JUMP</button>' +
                  '<button id="cs-debug-fly" style="' + button + '">FLY: OFF</button>' +
                  '<button id="cs-debug-sneak" style="' + button + '">SNEAK: OFF</button>' +
                  '<button id="cs-debug-sprint" style="' + button + '">SPRINT: OFF</button>' +
                '</div>' +
                '<div style="display:flex;gap:4px">' +
                  '<button id="cs-debug-fly-up" style="' + button + '">UP ▲</button>' +
                  '<button id="cs-debug-fly-down" style="' + button + '">DOWN ▼</button>' +
                '</div>' +
              '</div>' +
              '<div id="cs-debug-camera-hint" style="margin-top:4px;color:#dce8d6;font-size:9px">Drag · Rotate<br>Pinch · Zoom</div>' +
            '</div>' +
            '<div id="cs-debug-joystick" style="position:absolute;left:50%;bottom:12px;transform:translateX(-50%);width:108px;height:108px;border-radius:50%;border:2px solid rgba(205,225,185,.85);background:rgba(12,20,15,.48);box-shadow:0 2px 8px #0008;pointer-events:auto;touch-action:none;display:block">' +
              '<div id="cs-debug-joystick-knob" style="position:absolute;left:50%;top:50%;width:40px;height:40px;transform:translate(-50%,-50%);border-radius:50%;background:rgba(205,225,185,.9);border:1px solid #e6efdc"></div>' +
            '</div>';
        document.body.appendChild(panel);

        var selectedLab = 0;
        var joystick = panel.querySelector('#cs-debug-joystick');
        var joystickKnob = panel.querySelector('#cs-debug-joystick-knob');
        var sceneOptions = panel.querySelector('#cs-debug-scene-options');
        var sceneToggle = panel.querySelector('#cs-debug-scene-toggle');
        var sceneList = panel.querySelector('#cs-debug-scene-list');
        var sceneName = panel.querySelector('#cs-debug-scene-name');
        var sceneArrow = panel.querySelector('#cs-debug-scene-arrow');
        var worldControls = panel.querySelector('#cs-debug-world-controls');
        var playerControls = document.createElement('div');
        playerControls.id = 'cs-debug-player-controls';
        playerControls.style.cssText = 'position:absolute;left:8px;right:8px;bottom:10px;display:none;box-sizing:border-box;padding:7px;background:rgba(12,18,14,.82);border:1px solid rgba(190,210,180,.55);border-radius:7px;pointer-events:auto;';
        playerControls.innerHTML = '<div style="color:#ffff70;font-weight:bold;margin-bottom:5px">PLAYER INSPECTOR</div>' +
          '<div style="display:flex;gap:5px;margin-bottom:5px"><button id="cs-player-idle">IDLE</button><button id="cs-player-walk">WALK</button><button id="cs-player-run">RUN</button></div>' +
          '<div style="display:flex;gap:5px;margin-bottom:5px"><button id="cs-player-sneak">SNEAK</button><button id="cs-player-jump">JUMP</button><button id="cs-player-slide">SLIDE</button></div>' +
          '<div style="display:flex;gap:5px"><button id="cs-player-custom">CUSTOM PNG</button><button id="cs-player-skin-a">ARNIX 90</button><button id="cs-player-skin-b">GAMER</button><input id="cs-player-file" type="file" accept="image/png" style="display:none"></div>' +
          '<div id="cs-player-skin-status" style="font-size:9px;color:#dce8d6;margin-top:4px">Tap / Swipe Up: Jump · Swipe Down: Slide · Double Tap: Sneak</div>';
        panel.appendChild(playerControls);
        var playerButtonStyle = 'flex:1;min-width:0;min-height:31px;padding:4px;background:rgba(38,51,41,.96);color:#fff;border:1px solid #9bad92;border-radius:5px;font:10px monospace;';
        playerControls.querySelectorAll('button').forEach(function (button) { button.style.cssText = playerButtonStyle; });
        var playerFileInput = playerControls.querySelector('#cs-player-file');
        var playerSneakEnabled = false;
        var flyEnabled = false;
        var sneakEnabled = false;
        var sprintEnabled = false;
        function syncWorldModes() {
            if (typeof Module._debug_world_player_modes === 'function')
                Module._debug_world_player_modes(flyEnabled ? 1 : 0, sneakEnabled ? 1 : 0, sprintEnabled ? 1 : 0);
        }
        function stopFlyVertical() {
            if (typeof Module._debug_world_player_vertical === 'function')
                Module._debug_world_player_vertical(0);
        }

        names.forEach(function (name, index) {
            var option = document.createElement('button');
            option.type = 'button';
            option.textContent = (index === 0 ? '✓ ' : '') + name + ' · ' + states[index];
            option.style.cssText = button +
                'display:block;width:100%;min-height:34px;margin:3px 0;text-align:left;';
            option.addEventListener('click', function () {
                if (typeof Module._debug_select_lab === 'function' &&
                    Module._debug_select_lab(index) === 0) return;
                selectedLab = index;
                if (index !== 1) stopFlyVertical();
                worldControls.style.display = index === 1 ? 'flex' : 'none';
                playerControls.style.display = index === 4 ? 'block' : 'none';
                panel.querySelector('#cs-debug-world-panel').style.display = index === 4 ? 'none' : 'block';
                var cameraPanel = panel.querySelector('#cs-debug-camera-panel');
                cameraPanel.style.top = index === 4 ? '72px' : 'auto';
                cameraPanel.style.bottom = index === 4 ? 'auto' : '10px';
                sceneName.textContent = 'SCENE: ' + name.toUpperCase();
                sceneList.querySelectorAll('button').forEach(function (item, itemIndex) {
                    item.textContent = (itemIndex === index ? '✓ ' : '') +
                        names[itemIndex] + ' · ' + states[itemIndex];
                });
                panel.querySelector('#cs-debug-scene-status').textContent =
                    states[index] + (index <= 1 ? ' · scene active' : ' · no visual scene yet');
                joystick.style.display = index <= 1 ? 'block' : 'none';
                panel.querySelector('#cs-debug-camera-hint').innerHTML = index === 1
                    ? 'Drag · Look<br>Pinch · FOV'
                    : index === 4 ? 'Drag · Orbit<br>Pinch · Zoom' : 'Drag · Rotate<br>Pinch · Zoom';
                sceneOptions.style.display = 'none';
                sceneToggle.setAttribute('aria-expanded', 'false');
                sceneArrow.textContent = '▾';
            });
            sceneList.appendChild(option);
        });

        sceneToggle.addEventListener('click', function () {
            var expanded = sceneToggle.getAttribute('aria-expanded') === 'true';
            sceneToggle.setAttribute('aria-expanded', expanded ? 'false' : 'true');
            sceneOptions.style.display = expanded ? 'none' : 'block';
            sceneArrow.textContent = expanded ? '▾' : '▴';
        });


        function playerMode(mode) {
            if (typeof Module._debug_player_mode === 'function') Module._debug_player_mode(mode);
        }
        function playerAction(name, value) {
            var fn = Module['_debug_player_' + name];
            if (typeof fn === 'function') fn(value === undefined ? 1 : value);
        }
        playerControls.querySelector('#cs-player-idle').addEventListener('click', function(){playerMode(0);});
        playerControls.querySelector('#cs-player-walk').addEventListener('click', function(){playerMode(1);});
        playerControls.querySelector('#cs-player-run').addEventListener('click', function(){playerMode(2);});
        playerControls.querySelector('#cs-player-sneak').addEventListener('click', function(){
            playerSneakEnabled = !playerSneakEnabled;
            playerAction('sneak', playerSneakEnabled ? 1 : 0);
            this.textContent = playerSneakEnabled ? 'SNEAK: ON' : 'SNEAK';
        });
        playerControls.querySelector('#cs-player-jump').addEventListener('click', function(){playerAction('jump');});
        var slideButton = playerControls.querySelector('#cs-player-slide');
        slideButton.addEventListener('pointerdown', function(event){event.preventDefault();playerAction('slide',1);});
        ['pointerup','pointercancel','pointerleave'].forEach(function(type){
            slideButton.addEventListener(type,function(){playerAction('slide',0);});
        });
        playerControls.querySelector('#cs-player-custom').addEventListener('click',function(){playerFileInput.click();});
        playerFileInput.addEventListener('change',function(){
            var file=playerFileInput.files&&playerFileInput.files[0];if(!file)return;
            if(file.type!=='image/png'){panel.querySelector('#cs-player-skin-status').textContent='Please choose a PNG skin.';return;}
            var reader=new FileReader();
            reader.onload=function(){
                var bytes=new Uint8Array(reader.result);
                var ok=typeof setPlayerSkinPng==='function'&&setPlayerSkinPng(bytes);
                panel.querySelector('#cs-player-skin-status').textContent=ok?'Custom skin applied.':'Skin rejected: dimensions must match the GLB skin.';
            };
            reader.onerror=function(){panel.querySelector('#cs-player-skin-status').textContent='Could not read selected PNG.';};
            reader.readAsArrayBuffer(file);
        });
        function applyBundledSkin(fileName){
            try{
                if(!Module.FS||typeof Module.FS.readFile!=='function')throw new Error('Embedded asset filesystem unavailable');
                var bytes=Module.FS.readFile('/assets/player/arnix/'+fileName);
                var ok=typeof setPlayerSkinPng==='function'&&setPlayerSkinPng(bytes);
                panel.querySelector('#cs-player-skin-status').textContent=ok?'Skin applied: '+fileName:'Skin rejected: check PNG dimensions.';
            }catch(error){panel.querySelector('#cs-player-skin-status').textContent='Preset unavailable in this build.';}
        }
        playerControls.querySelector('#cs-player-skin-a').addEventListener('click',function(){applyBundledSkin('arnix90.png');});
        playerControls.querySelector('#cs-player-skin-b').addEventListener('click',function(){applyBundledSkin('gamerarnabxyz.png');});

        function adjustCamera(yaw, pitch, zoom) {
            if (typeof Module._debug_camera_adjust === 'function')
                Module._debug_camera_adjust(yaw, pitch, zoom);
        }

        var joystickPointer = null;
        var lastStickX = 0;
        var lastStickY = 0;
        var joystickMoveTimer = 0;
        var lastJoystickTick = 0;
        function moveJoystick(event) {
            var rect = joystick.getBoundingClientRect();
            var max = rect.width * 0.30;
            var dx = event.clientX - (rect.left + rect.width * 0.5);
            var dy = event.clientY - (rect.top + rect.height * 0.5);
            var length = Math.hypot(dx, dy);
            if (length > max && length > 0) {
                dx *= max / length;
                dy *= max / length;
            }
            var nx = dx / max;
            var ny = dy / max;
            joystickKnob.style.transform = 'translate(calc(-50% + ' + dx + 'px),calc(-50% + ' + dy + 'px))';
            lastStickX = nx;
            lastStickY = ny;
        }
        joystick.addEventListener('pointerdown', function (event) {
            event.preventDefault();
            event.stopPropagation();
            joystickPointer = event.pointerId;
            if (joystick.setPointerCapture) joystick.setPointerCapture(event.pointerId);
            lastStickX = 0;
            lastStickY = 0;
            moveJoystick(event);
            if (joystickMoveTimer) window.clearInterval(joystickMoveTimer);
            lastJoystickTick = performance.now();
            joystickMoveTimer = window.setInterval(function () {
                if (joystickPointer === null || selectedLab > 1) return;
                if (selectedLab === 1 && typeof Module._debug_world_player_move === 'function') {
                    var now = performance.now();
                    var dt = Math.min(0.05, Math.max(0.001, (now - lastJoystickTick) / 1000));
                    lastJoystickTick = now;
                    Module._debug_world_player_move(lastStickX, -lastStickY, dt);
                } else if (selectedLab === 0 && typeof Module._debug_camera_move === 'function') {
                    Module._debug_camera_move(lastStickX * 0.10, -lastStickY * 0.10);
                }
            }, 16);
        });
        joystick.addEventListener('pointermove', function (event) {
            if (event.pointerId !== joystickPointer) return;
            event.preventDefault();
            event.stopPropagation();
            moveJoystick(event);
        });
        function endJoystick(event) {
            if (event.pointerId !== joystickPointer) return;
            joystickPointer = null;
            if (joystickMoveTimer) {
                window.clearInterval(joystickMoveTimer);
                joystickMoveTimer = 0;
            }
            lastStickX = 0;
            lastStickY = 0;
            lastJoystickTick = 0;
            joystickKnob.style.transform = 'translate(-50%,-50%)';
        }
        joystick.addEventListener('pointerup', endJoystick);
        joystick.addEventListener('pointercancel', endJoystick);
        panel.querySelector('#cs-debug-zoom-out').addEventListener('click', function () {
            if (selectedLab <= 1 || selectedLab === 4) adjustCamera(0, 0, 0.12);
        });
        panel.querySelector('#cs-debug-zoom-in').addEventListener('click', function () {
            if (selectedLab <= 1 || selectedLab === 4) adjustCamera(0, 0, -0.12);
        });
        panel.querySelector('#cs-debug-jump').addEventListener('click', function () {
            if (selectedLab === 1 && typeof Module._debug_world_player_jump === 'function')
                Module._debug_world_player_jump();
        });
        panel.querySelector('#cs-debug-fly').addEventListener('click', function () {
            if (selectedLab !== 1) return;
            flyEnabled = !flyEnabled;
            panel.querySelector('#cs-debug-fly').textContent = flyEnabled ? 'FLY: ON' : 'FLY: OFF';
            if (!flyEnabled) stopFlyVertical();
            syncWorldModes();
        });
        panel.querySelector('#cs-debug-sneak').addEventListener('click', function () {
            if (selectedLab !== 1) return;
            sneakEnabled = !sneakEnabled;
            panel.querySelector('#cs-debug-sneak').textContent = sneakEnabled ? 'SNEAK: ON' : 'SNEAK: OFF';
            syncWorldModes();
        });
        panel.querySelector('#cs-debug-sprint').addEventListener('click', function () {
            if (selectedLab !== 1) return;
            sprintEnabled = !sprintEnabled;
            panel.querySelector('#cs-debug-sprint').textContent = sprintEnabled ? 'SPRINT: ON' : 'SPRINT: OFF';
            syncWorldModes();
        });
        function bindFlyVertical(id, axis) {
            var control = panel.querySelector(id);
            control.addEventListener('pointerdown', function (event) {
                event.preventDefault();
                if (control.setPointerCapture) control.setPointerCapture(event.pointerId);
                if (selectedLab === 1 && flyEnabled &&
                    typeof Module._debug_world_player_vertical === 'function')
                    Module._debug_world_player_vertical(axis);
            });
            control.addEventListener('pointerup', stopFlyVertical);
            control.addEventListener('pointercancel', stopFlyVertical);
            control.addEventListener('lostpointercapture', stopFlyVertical);
        }
        bindFlyVertical('#cs-debug-fly-up', 1);
        bindFlyVertical('#cs-debug-fly-down', -1);

        // Keep the WebGL canvas underneath the HUD and restore every touched inline offset.
        var canvas = document.querySelector('#canvas');
        var styleKeys = ['display', 'position', 'top', 'left', 'right', 'bottom',
            'width', 'height', 'zIndex', 'touchAction'];
        var oldCanvasStyles = null;
        if (canvas) {
            oldCanvasStyles = {};
            styleKeys.forEach(function (key) { oldCanvasStyles[key] = canvas.style[key]; });
            canvas.style.display = 'block';
            canvas.style.position = 'fixed';
            canvas.style.top = '0';
            canvas.style.left = '0';
            canvas.style.right = 'auto';
            canvas.style.bottom = 'auto';
            canvas.style.width = '100vw';
            canvas.style.height = '100vh';
            canvas.style.zIndex = '99998';
            canvas.style.touchAction = 'none';
        }

        var pointers = new Map();
        var previousDistance = 0;
        var multiPointerGesture = false;
        var lastPlayerTapAt = 0;
        var pendingPlayerTapTimer = 0;
        function pointerDistance() {
            var points = Array.from(pointers.values());
            if (points.length < 2) return 0;
            return Math.hypot(points[0].x - points[1].x, points[0].y - points[1].y);
        }
        function onPointerDown(event) {
            pointers.set(event.pointerId, { x:event.clientX,y:event.clientY,startX:event.clientX,startY:event.clientY,startAt:performance.now() });
            if (canvas && canvas.setPointerCapture) canvas.setPointerCapture(event.pointerId);
            if (pointers.size >= 2) { multiPointerGesture = true; previousDistance = pointerDistance(); }
        }
        function onPointerMove(event) {
            if (!pointers.has(event.pointerId)) return;
            var previous = pointers.get(event.pointerId);
            pointers.set(event.pointerId, { x:event.clientX,y:event.clientY,startX:previous.startX,startY:previous.startY,startAt:previous.startAt });
            if (pointers.size >= 2) {
                var distance = pointerDistance();
                if (previousDistance > 0 && distance > 0 && (selectedLab <= 1 || selectedLab === 4))
                    adjustCamera(0, 0, (previousDistance - distance) * 0.002);
                previousDistance = distance;
            } else if (selectedLab === 1) {
                adjustCamera((event.clientX - previous.x) * 0.008,-(event.clientY - previous.y) * 0.006,0);
            } else if (selectedLab === 0) {
                adjustCamera(-(event.clientX - previous.x) * 0.008,(event.clientY - previous.y) * 0.006,0);
            } else if (selectedLab === 4) {
                adjustCamera((event.clientX - previous.x) * 0.008,-(event.clientY - previous.y) * 0.006,0);
            }
            event.preventDefault();
        }
        function onPointerEnd(event) {
            var point=pointers.get(event.pointerId);
            if(point&&selectedLab===4&&pointers.size===1&&!multiPointerGesture&&event.type==='pointerup'){
                var rect=canvas.getBoundingClientRect();
                var px=point.startX-rect.left,py=point.startY-rect.top;
                var onPlayer=px>rect.width*.24&&px<rect.width*.76&&py>rect.height*.16&&py<rect.height*.86;
                var dx=event.clientX-point.startX,dy=event.clientY-point.startY;
                if(onPlayer&&Math.abs(dy)>38){
                    if(pendingPlayerTapTimer){window.clearTimeout(pendingPlayerTapTimer);pendingPlayerTapTimer=0;}
                    if(dy<0)playerAction('jump');
                    else{playerAction('slide',1);window.setTimeout(function(){playerAction('slide',0);},650);}
                }else if(onPlayer&&Math.abs(dx)<28&&Math.abs(dy)<28&&performance.now()-point.startAt<320){
                    var now=performance.now();
                    if(pendingPlayerTapTimer&&now-lastPlayerTapAt<330){
                        window.clearTimeout(pendingPlayerTapTimer);pendingPlayerTapTimer=0;
                        playerSneakEnabled=!playerSneakEnabled;playerAction('sneak',playerSneakEnabled?1:0);
                        var sneakButton=playerControls.querySelector('#cs-player-sneak');
                        sneakButton.textContent=playerSneakEnabled?'SNEAK: ON':'SNEAK';
                    }else{
                        lastPlayerTapAt=now;
                        pendingPlayerTapTimer=window.setTimeout(function(){pendingPlayerTapTimer=0;playerAction('jump');},330);
                    }
                }
            }
            pointers.delete(event.pointerId);
            previousDistance=pointers.size===2?pointerDistance():0;
            if(pointers.size===0)multiPointerGesture=false;
        }
        if (canvas) {
            canvas.addEventListener('pointerdown', onPointerDown);
            canvas.addEventListener('pointermove', onPointerMove);
            canvas.addEventListener('pointerup', onPointerEnd);
            canvas.addEventListener('pointercancel', onPointerEnd);
        }

        var statsTimer = window.setInterval(function () {
            if (!panel.isConnected) {
                window.clearInterval(statsTimer);
            if(pendingPlayerTapTimer)window.clearTimeout(pendingPlayerTapTimer);
                return;
            }
            var fps = typeof Module._debug_get_fps === 'function' ? Module._debug_get_fps() : 0;
            var ms = typeof Module._debug_get_frame_time_ms === 'function' ? Module._debug_get_frame_time_ms() : 0;
            var chunks = typeof Module._debug_get_active_chunks === 'function' ? Module._debug_get_active_chunks() : 0;
            var faces = typeof Module._debug_get_visible_faces === 'function' ? Module._debug_get_visible_faces() : 0;
            var batches = typeof Module._debug_get_draw_calls === 'function' ? Module._debug_get_draw_calls() : 0;
            var memory = typeof Module._debug_get_memory_kb === 'function' ? Module._debug_get_memory_kb() : 0;
            panel.querySelector('#cs-debug-stats').textContent =
                'FPS: ' + fps.toFixed(1) + '\nFrame: ' + ms.toFixed(2) + ' ms\nDraw calls: ' + batches;
            panel.querySelector('#cs-debug-world').textContent =
                'Chunks: ' + chunks + '\nFaces: ' + faces + '\nMesh: ' + memory + ' KB';
        }, 500);

        panel.querySelector('#cs-debug-close').addEventListener('click', function () {
            if (typeof Module._debug_set_enabled === 'function') Module._debug_set_enabled(0);
            flyEnabled = false;
            sneakEnabled = false;
            sprintEnabled = false;
            syncWorldModes();
            stopFlyVertical();
            window.clearInterval(statsTimer);
            if (canvas) {
                canvas.removeEventListener('pointerdown', onPointerDown);
                canvas.removeEventListener('pointermove', onPointerMove);
                canvas.removeEventListener('pointerup', onPointerEnd);
                canvas.removeEventListener('pointercancel', onPointerEnd);
                if (oldCanvasStyles) styleKeys.forEach(function (key) { canvas.style[key] = oldCanvasStyles[key]; });
            }
            panel.remove();
            previousDisplay.forEach(function (entry) {
                if (entry) entry.element.style.display = entry.display;
            });
            var url = new URL(window.location.href);
            url.searchParams.delete('debug');
            window.history.replaceState({}, '', url.pathname + url.search + url.hash);
        });
    }
})();
