/** @schema 2.11 */
const ticks = [];
for (let px = 0; px <= 1100; px += 25) {
  ticks.push({type: "rectangle", name: px + " px", x: 0, y: px / 1120 * pencil.height, width: px % 100 === 0 ? 12 : 4, height: 1, fill: "#8EA799"});
}
return ticks;