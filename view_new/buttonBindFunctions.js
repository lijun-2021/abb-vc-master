function 新增变迁() {
  //!! add_place 和 add_transition 函数有bug，增加了之后变迁的长方形会消失。后续改正
  var input1 = d3.select("#input1").property("value")
  var input2 = d3.select("#input2").property("value")
  var input3 = d3.select("#input3").property("value")
  //找到指向新增对象的库所
  var s1 = findAddedNode(nodes, input1);
  var s2 = findAddedNode(nodes, input2);
  console.assert(s1 != false)
  console.assert(s2 != false)
  var ind_places = num_places + 1;
  nodes.splice(num_places, 0, { id: "p" + ind_places, mark: Number(input3) });
  place_json.push({ id: "p" + ind_places, mark: Number(input3) });
  if (input1 != "") { links_json.push({ source: s1, target: nodes[num_places], sour: input1, end: "p" + ind_places }); }
  if (input2 != "") { links_json.push({ source: nodes[num_places], target: s2, sour: "p" + ind_places, end: input2 }); }
  num_places++;
  for (i = 0; i < nodes.length; i++) {
    if (i < num_places) {
      place_json[i] = nodes[i];
    } else {
      transition_json[i - num_places] = nodes[i];
    }
  }
  update_place();
}
function 新增库所() {
  var input1 = d3.select("#input1").property("value")
  var input2 = d3.select("#input2").property("value")
  console.log(input1)
  if (input1 == "") {
    alert("请输入正确起始或终止位置")
  }
  else {
    //找到指向新增对象的库所
    var s1 = findAddedNode(nodes, input1);
    var s2 = findAddedNode(nodes, input2);
    console.assert(s1 != false)
    console.assert(s2 != false)
    var ind_transitions = num_transitions + 1;
    nodes.push({ id: "t" + ind_transitions });
    transition_json.push({ id: "t" + ind_transitions });
    links_json.push({ source: s1, target: nodes[nodes.length - 1], sour: input1, end: "t" + ind_transitions });
    links_json.push({ source: nodes[nodes.length - 1], target: s2, sour: "t" + ind_transitions, end: input2 });
    num_transitions++;
    for (i = 0; i < nodes.length; i++) {
      if (i < num_places) {
        place_json[i] = nodes[i];
      } else {
        transition_json[i - num_places] = nodes[i];
      }
    }
    update_transition();
  }
}
function 查看json(){
  const json输出 = 生成保存json()
  console.log(json输出)
}
function 下载json(){
  const json输出 = 生成保存json()
  saveJSON(json输出, "position.json")
}
function stopsimulation(){
  if(simulationIsEnable)
  { //simulation.stop();
    simulationIsEnable=false;
  }
  else
    //alert("simulation has been stoped");
    console.log("simulation has been stoped");
}
function restartsimulation(){
  simulation.alphaTarget(.2).restart();
  simulationIsEnable=true;
}
function backToLastStep(){
  if(currentState.length-1!=0)
  {
    currentState.pop();
    var laststep=currentState.pop();
    //console.log(laststep)
    places.each(function(d,i){
      d3.select(this).attr("mark",function(d){return Number (laststep[i])})    
    })
    start(svg_1,transitions,link,links);
    update(svg_1,g1);
  }
  else
    console.log("this node is root")
}
function close_c(){
// 关闭C++程序
  ws.send("close");
  console.log("close");
}
function stop_play(){
  // 停止演化
  clearTimeout(timer)
  setTimeout(function(){    
    start(svg_1, transitions, link, links_json);
   update(svg_1, g1); }, 托肯速度*2);
}

//****************************************修改行间距按钮函数**************************************
function 修改行间距() {
  var input4 = d3.select("#input4").property("value")
  console.log(input4)
  if (input4 == "") {
    alert("请输入正确的行间距")
  }
  else {
    行间距 = input4;
    update_transition()
    update_place()
  }
}
//****************************************修改列间距按钮函数**************************************
function 修改列间距() {
  var input5 = d3.select("#input5").property("value")
  console.log(input5)
  if (input5 == "") {
    alert("请输入正确的列间距")
  }
  else {
    列间距 = input5;
    update_transition()
    update_place()
  }
}
//****************************************修改托肯速度按钮函数************************************
function 修改托肯速度() {
  var input6 = d3.select("#input6").property("value")
  console.log(input6)
  if (input6 == "") {
    alert("请输入正确的速度")
  }
  else {
    托肯速度 = 1 / (input6 / 100000);
  }
}

function hide_popups(){
  $(".on_changes").hide();
}
