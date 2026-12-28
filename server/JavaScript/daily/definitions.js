'use strict'
/** @param {Pick<import('../game').Game,'quest'>} game */
module.exports = game => {
  game.quest.register({
    id:91001,nativeId:2901,prefix:'JsForest',dayKey:29101,
    enabled:true,period:'daily',actor:19630,
    name:'[日常]清理森林泥浆怪',short:'泥浆怪',area:'麦穗平原',
    monster:806003,goal:3,item:102,itemName:'小型生命药水',quantity:3,
    hunt:{map:25,x:166,y:351,npc:0,name:'森林泥浆怪',link:'去任务地点'},
    turnIn:{map:25,x:140,y:310,npc:11821,name:'老镇长贝安',link:'返回老镇长贝安交付'}
  })
}
