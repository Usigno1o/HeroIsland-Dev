// 练级分钟范围，休息/闲逛/站街/摆摊概率，城镇停留秒数，摆摊分钟范围，索敌半径上限
module.exports={
 balanced: [12,30, 15,30,30,25, 90,360, 5,15,24],
 grinder:  [30,50, 10,30,45,15, 45,100, 5,10,24],
 casual:   [8,18,  30,25,35,10, 240,600, 5,10,16],
 merchant: [8,15,  10,10,10,70, 90,240, 20,40,18],
 fighter:  [20,40, 10,50,30,10, 45,120, 5,10,24],
 social:   [8,16,  10,55,25,10, 300,720, 5,15,16]
}

// 首次锁定或切换目标时，当轮响应的概率（百分比）。其余延后一个调度周期。
Object.defineProperty(module.exports,'instant',{value:{
 balanced:75, fighter:90, grinder:85, social:80, merchant:70, casual:65
}})

// 连续两次被同一敌方玩家击杀后的求援概率、同阵营响应半径（格）。未求援则换区。
Object.defineProperty(module.exports,'aid',{value:{
 balanced:[50,22], grinder:[15,14], casual:[0,12], merchant:[0,0],
 fighter:[100,36], social:[100,32]
}})
