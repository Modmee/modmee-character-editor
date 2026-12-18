import http from 'node:http';
import fs from 'node:fs';
import path from 'node:path';
import {setTimeout as delay} from 'node:timers/promises';

export async function waitForRender({child,isDone,hasError,getWrites,getLastActivity,
    timeoutMs=120000,pollMs=500,now=Date.now,sleep=delay}) {
    while(!isDone()&&now()-getLastActivity()<timeoutMs){
        if(child.signalCode!==null)throw Error(`browser exited via ${child.signalCode}`);
        if(child.exitCode!==null&&child.exitCode!==0)throw Error(`browser exited with code ${child.exitCode}`);
        // On Windows, an elevated Edge or Chrome launcher can exit successfully
        // after handing off to a non-elevated browser process. The render callback
        // and inactivity timeout track the browser work, not that first PID.
        await sleep(pollMs);
    }
    if(hasError()||!isDone()||!getWrites())throw Error('incomplete render');
}

function devToolsPortIsOpen(port) {
    return new Promise(resolve=>{
        let settled=false;
        const finish=open=>{if(!settled){settled=true;resolve(open);}};
        const request=http.get({hostname:'127.0.0.1',port:Number(port),path:'/json/version'},res=>{
            res.resume();
            finish(true);
        });
        request.setTimeout(500,()=>{request.destroy();finish(true);});
        request.on('error',()=>finish(false));
    });
}

export async function closeBrowser(profile,{WebSocketImpl=WebSocket,timeoutMs=15000,
    now=Date.now,sleep=delay,portIsOpen=devToolsPortIsOpen}={}) {
    const portFile=path.join(profile,'DevToolsActivePort');
    if(!fs.existsSync(portFile))return false;
    let port,dev;
    try{[port,dev]=fs.readFileSync(portFile,'utf8').trim().split(/\r?\n/);}
    catch(error){if(error.code==='ENOENT')return false;throw error;}
    if(!/^\d+$/.test(port||'')||Number(port)<1||Number(port)>65535||!dev?.startsWith('/'))
        throw Error('invalid DevToolsActivePort');
    const ws=new WebSocketImpl(`ws://127.0.0.1:${port}${dev}`);
    await new Promise((resolve,reject)=>{
        const timeout=setTimeout(()=>{ws.close();reject(Error('browser close timed out'));},timeoutMs);
        ws.onopen=()=>ws.send(JSON.stringify({id:1,method:'Browser.close'}));
        ws.onclose=()=>{clearTimeout(timeout);resolve();};
        ws.onerror=()=>{clearTimeout(timeout);reject(Error('browser close failed'));};
    });
    const deadline=now()+timeoutMs;
    while(await portIsOpen(port)){
        if(now()>=deadline)throw Error('browser did not stop listening on DevTools port');
        await sleep(100);
    }
    const removeDeadline=now()+timeoutMs;
    while(true){
        try{fs.rmSync(profile,{recursive:true,force:true});break;}
        catch(error){
            if(!['EBUSY','EPERM','ENOTEMPTY'].includes(error.code)||now()>=removeDeadline)
                throw Error(`browser profile could not be removed (${error.code||error.message})`);
            await sleep(100);
        }
    }
    return true;
}
