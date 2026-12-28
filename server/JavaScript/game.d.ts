export type EventName = 'player.login'|'player.logout'|'player.map'|'player.level'|'player.revive'|'monster.kill'|'npc.click'|'item.useRequested'|'item.discardRequested'
export type Handler<T> = (event:T)=>void|Promise<void>
export type GameEvent = Readonly<{eventId:string,at:number,type:EventName,actorId:19630,id:number,x:number,y:number}>
export type Boss = Readonly<{id:850022,mapId:107,instanceId:number,status:'unknown'|'absent'|'alive'|'defeated',hp:number|null,maxHp:number|null,tileX:number|null,tileY:number|null,sampledAt:number,accepted:number}>
export type Grant = {goodsId:102,count:1,via:'mail'|'bag',grantId:string}
export type Receipt = {grantId:string,via:'mail'|'bag',status:string,before:number|null,after:number|null}
export interface Player {
 snapshot():Promise<{id:19630,mapId:number,x:number,y:number,level:number,hp:number,maxHp:number}>
 message(text:string):Promise<void>
 count(goodsId:102):Promise<number>
 give(grant:Grant):Promise<Receipt>
}
export interface QuestRoute { map:number; x:number; y:number; npc:number; name:string; link:string }
export interface KillQuest {
 id:number; nativeId:number; prefix:string; dayKey:number; enabled:boolean
 period:'daily'|'weekly'|'monthly'; actor:19630
 name:string; short:string; area:string; monster:number; goal:number
 item:number; itemName:string; quantity:number; hunt:QuestRoute; turnIn:QuestRoute
}
export interface Game {
 quest:{register(config:KillQuest):void}
 player(id:19630):Player
 monster:{spawnNear(actorId:19630,monsterId:806003):Promise<{id:806003,instanceId:number,x:number,y:number}>}
 npc:{onClick(id:number,fn:Handler<GameEvent>):void}
 item:{onUseRequest(id:number,fn:Handler<GameEvent>):void}
 drop:{
   onKill(id:806003,fn:Handler<GameEvent>):void
   register(rule:{key:string,monsterId:806003,goodsId:102,via?:'mail'|'bag',chance?:number}):void
 }
 state:{get<T>(key:string,fallback:T):T;get<T=unknown>(key:string):T|null;set(key:string,value:unknown):void}
 daily(key:string,time:string,fn:Handler<number>):void
 every(seconds:number,fn:Handler<number>):void
 on(event:EventName,fn:Handler<GameEvent>):void
 on(event:'bossChanged',fn:Handler<Boss>):void
 /** Legacy single objective, consumed once. */
 on(event:'monsterKilled',fn:(e:{playerId:19630,monsterId:806003,objectiveId:string,killedAt:number,mapId:number,tileX:number,tileY:number})=>Promise<Receipt>):void
 getBossStatus(id:850022):Promise<Boss>
 setBossLabel(boss:Boss,text:string):void
 giveItem(grant:Grant & {actorId:19630}):Promise<Receipt>
}
