'use strict'
const fs = require('node:fs')
const path = require('node:path')
const {plan} = require('./batch.cjs')
const {compile} = require('./manager.cjs')

function generate(config) {
  const {count, defaults, initial, groups, overrides = {}} = config
  if (!Number.isInteger(count) || count < 1 || count > 999999) throw Error('count must be 1..999999')
  if (!Array.isArray(groups) || groups[0]?.from !== 7) throw Error('First group starts at 7')
  const legacy = [[9,1],[9,1],[9,2],[10,3],[10,2]]
  const roles = ['grinder','casual','merchant','fighter','social']
  const base = legacy.map(([red,blue], i) => ({
    ...defaults, slot:i+1, levelCap:0, personality:roles[i], migration:{red,blue}
  }))
  base.push({...defaults, slot:6, personality:'grinder', initial})
  const rows = base.slice(0,count)
  for (let i=0; i<groups.length; i++) {
    const {from,camp} = groups[i]
    if (!Number.isInteger(from) || from <= (groups[i-1]?.from ?? 6) || ![0,1].includes(camp))
      throw Error('Invalid group at index '+i)
    const last = Math.min(count,(groups[i+1]?.from ?? count+1)-1)
    if (from>last) continue
    for (const b of plan(from,last,base,[])) rows.push({...b,enabled:defaults.enabled,camp})
  }
  for (const [id, changes] of Object.entries(overrides)) {
    if (!/^[1-9]\d*$/.test(id) || +id>count || !changes || typeof changes!=='object' || 'slot' in changes)
      throw Error('Invalid override '+id)
    const b=rows[id-1]
    for(const [k,v] of Object.entries(changes)) {
      if(!Object.hasOwn(b,k) && k!=='camp') throw Error('Unknown setting '+k)
      b[k]=['initial','migration'].includes(k)?{...b[k],...v}:v
    }
  }
  compile(rows)
  return rows
}
const local = path.join(__dirname,'config.local.json')
const cfg = require(fs.existsSync(local)?local:'./config.json')
module.exports = generate(cfg)
Object.defineProperty(module.exports,'generate',{value:generate})
