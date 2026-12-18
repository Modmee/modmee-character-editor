import assert from 'node:assert/strict';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import test from 'node:test';
import {closeBrowser,waitForRender} from './browser_lifecycle.mjs';

test('waits for the renderer after a successful browser launcher exit', async()=>{
    let now=0,done=false;
    await waitForRender({
        child:{exitCode:0,signalCode:null},
        isDone:()=>done,
        hasError:()=>false,
        getWrites:()=>1,
        getLastActivity:()=>0,
        timeoutMs:20,
        pollMs:1,
        now:()=>now,
        sleep:async ms=>{now+=ms;done=now>=2;},
    });
    assert.equal(done,true);
});

test('fails promptly when the browser exits unsuccessfully', async()=>{
    await assert.rejects(waitForRender({
        child:{exitCode:1,signalCode:null},
        isDone:()=>false,
        hasError:()=>false,
        getWrites:()=>0,
        getLastActivity:()=>0,
        now:()=>0,
        sleep:async()=>{},
    }),/browser exited with code 1/);
});

test('preserves the inactivity timeout when the launcher exited successfully', async()=>{
    let now=0;
    await assert.rejects(waitForRender({
        child:{exitCode:0,signalCode:null},
        isDone:()=>false,
        hasError:()=>false,
        getWrites:()=>0,
        getLastActivity:()=>0,
        timeoutMs:3,
        pollMs:1,
        now:()=>now,
        sleep:async ms=>{now+=ms;},
    }),/incomplete render/);
});

test('closes the browser by its DevTools endpoint after the launcher exits', async t=>{
    const profile=fs.mkdtempSync(path.join(os.tmpdir(),'modmee-browser-lifecycle-'));
    t.after(()=>fs.rmSync(profile,{recursive:true,force:true}));
    fs.writeFileSync(path.join(profile,'DevToolsActivePort'),'9222\n/devtools/browser/test-id\n');
    let url,command;
    class FakeWebSocket {
        constructor(value){url=value;queueMicrotask(()=>this.onopen?.());}
        send(value){command=JSON.parse(value);queueMicrotask(()=>this.onclose?.());}
    }
    let checks=0,sleeps=0;
    await closeBrowser(profile,{
        WebSocketImpl:FakeWebSocket,
        portIsOpen:async()=>++checks<3,
        sleep:async()=>{sleeps++;},
    });
    assert.equal(url,'ws://127.0.0.1:9222/devtools/browser/test-id');
    assert.equal(command.method,'Browser.close');
    assert.equal(checks,3);
    assert.equal(sleeps,2);
    assert.equal(fs.existsSync(profile),false);
});
