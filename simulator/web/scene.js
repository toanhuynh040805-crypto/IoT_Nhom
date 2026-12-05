// True 3D when Three.js is available; honest 2D fallback otherwise.
export async function createScene(root) {
  const canvas=document.getElementById("fallback"), note=document.getElementById("sceneNote");
  let pos=-4, a=100,b=100, multiple=false, redraw;
  const fallback=()=>{
    const w=canvas.clientWidth,h=canvas.clientHeight;canvas.width=w;canvas.height=h;
    const c=canvas.getContext("2d"); if(!c)return;
    const sx=x=>w*(0.12+(x+4)*.095), sy=y=>h*(.27+y*.4);
    c.fillStyle="#d9e4ee";c.fillRect(0,0,w,h);
    c.fillStyle="#fff";c.fillRect(sx(-4),sy(0),sx(4)-sx(-4),sy(1)-sy(0));
    c.fillStyle="#2c4962";c.fillRect(sx(-4),sy(0)-12,sx(4)-sx(-4),12);
    [-1.5,1.5].forEach((x,i)=>{c.fillStyle=(i?b:a)<50?"#62c7ed77":"#62c7ed26";c.fillRect(sx(x)-22,sy(0),44,sy(1)-sy(0));c.fillStyle="#195a80";c.fillRect(sx(x)-16,sy(0)-15,32,18);c.fillStyle="#fff";c.font="bold 12px sans-serif";c.fillText(i?"B":"A",sx(x)-4,sy(0)-2)});
    c.fillStyle="#1e557e";c.beginPath();c.arc(sx(pos),sy(.5),13,0,2*Math.PI);c.fill();
    if(multiple){c.beginPath();c.arc(sx(1.5),sy(.5),13,0,2*Math.PI);c.fill()}
    c.fillStyle="#243d56";c.font="13px sans-serif";c.fillText("Ngoài",sx(-4),sy(1)+25);c.fillText("Trong",sx(4)-36,sy(1)+25);
  }; redraw=fallback;fallback();
  try {
    const T=await import("https://cdn.jsdelivr.net/npm/three@0.160.1/build/three.module.js");
    const scene=new T.Scene();scene.background=new T.Color(0xe8eff7);
    const camera=new T.PerspectiveCamera(42,root.clientWidth/root.clientHeight,.1,100);
    camera.position.set(7,9,10);camera.lookAt(0,.45,0);
    const renderer=new T.WebGLRenderer({antialias:true});renderer.setPixelRatio(Math.min(devicePixelRatio,2));
    renderer.shadowMap.enabled=true;root.appendChild(renderer.domElement);canvas.style.display="none";
    scene.add(new T.HemisphereLight(0xffffff,0x718299,2.5));
    const light=new T.DirectionalLight(0xffffff,2);light.position.set(2,8,4);light.castShadow=true;scene.add(light);
    const mat=(color,opacity=1)=>new T.MeshStandardMaterial({color,transparent:opacity<1,opacity,depthWrite:opacity===1});
    const box=(x,y,z,w,h,d,color)=>{let m=new T.Mesh(new T.BoxGeometry(w,h,d),mat(color));m.position.set(x,y,z);m.castShadow=true;m.receiveShadow=true;scene.add(m);return m};
    box(0,-.12,0,10,.22,2.9,0xd0dbe6);box(0,1,-1.35,10,2,.17,0xa8b9cb);box(0,.12,1.35,10,.24,.17,0xa8b9cb);
    // Front wall is cut away to show the single corridor; no side access in the model.
    for(let i=-4;i<=4;i++)box(i,.003,0,.025,.01,2.5,0xbac8d4);
    box(0,1.35,-1.22,.8,.5,.16,0x24394d);box(0,1.45,-1.11,.55,.18,.03,0x93c9a5);
    const zones=[];
    for(const x of [-1.5,1.5]){
      box(x,1,-1.18,.48,.25,.13,0x175e8d);
      for(const dx of [-.13,.13]){let m=new T.Mesh(new T.CylinderGeometry(.085,.085,.07,24),mat(0xdbe3e8));m.rotation.x=Math.PI/2;m.position.set(x+dx,1,-1.06);scene.add(m)}
      const z=new T.Mesh(new T.BoxGeometry(.95,.035,2.45),mat(0x20a9dc,.12));z.position.set(x,.035,0);scene.add(z);zones.push(z);
    }
    function person(color){
      const g=new T.Group();
      const add=(geo,m,x,y,z)=>{const mesh=new T.Mesh(geo,mat(m));mesh.position.set(x,y,z);g.add(mesh);};
      add(new T.SphereGeometry(.16,20,16),0xd6a37e,0,1.36,0);
      add(new T.BoxGeometry(.32,.47,.23),color,0,.99,0);
      for(const x of [-.11,.11]){add(new T.BoxGeometry(.12,.54,.13),0x26384e,x,.47,0);add(new T.BoxGeometry(.14,.1,.23),0x182e40,x,.15,.04)}
      for(const x of [-.23,.23])add(new T.BoxGeometry(.1,.44,.12),0xd6a37e,x,.98,0);
      scene.add(g);return g;
    }
    const human=person(0x246b9c), second=person(0x24957d);second.visible=false;
    redraw=()=>{human.position.set(pos,0,0);second.visible=multiple;second.position.set(1.5,0,0);
      zones[0].material.opacity=a<50?.55:.12;zones[1].material.opacity=b<50?.55:.12;
      const w=root.clientWidth,h=root.clientHeight;if(renderer.domElement.width!==Math.round(w*renderer.getPixelRatio())||renderer.domElement.height!==Math.round(h*renderer.getPixelRatio())){renderer.setSize(w,h,false);camera.aspect=w/h;camera.updateProjectionMatrix()}
      renderer.render(scene,camera);
    };
    note.textContent="3D • A: trái / B: phải • vách trước cắt để quan sát";
    redraw();
  } catch(e){note.textContent="Sơ đồ 2D dự phòng — không tải được Three.js/WebGL";canvas.style.display="block";redraw=fallback;fallback()}
  new ResizeObserver(()=>redraw()).observe(root);
  return {update(x,da,db,both=false){pos=x;a=da;b=db;multiple=both;redraw()}};
}
