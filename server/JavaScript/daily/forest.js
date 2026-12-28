'use strict'
// Preserve the original offline harness and its Q1 channel.
const r=require('./registry'),catalog=r.registry()
require('./definitions')({quest:catalog})
const quest=catalog.list.find(q=>q.id===91001)
module.exports={quest,decide:(...a)=>r.decide(quest,...a),serve:(...a)=>r.serve(quest,...a),tracking:(...a)=>r.tracking(quest,...a)}
