// Original 24-unit line drawings rendered to transparent, high-resolution button images.
struct ButtonImages {
 map<pair<int,int>,unique_ptr<Bitmap>> cache;
 void draw(Graphics&g,int x,int y,int i,int rgb){
  auto& slot=cache[{i,rgb}];
  if(!slot){
   slot=make_unique<Bitmap>(72,72,PixelFormat32bppPARGB);
   Graphics v(slot.get());v.Clear(Color(0,0,0,0));v.SetSmoothingMode(SmoothingModeAntiAlias);v.ScaleTransform(3,3);
   Pen p(col(rgb),1.9f);p.SetLineCap(LineCapRound,LineCapRound,DashCapRound);p.SetLineJoin(LineJoinRound);
   SolidBrush fill(col(rgb));
   auto path=[&](initializer_list<Point> pts){v.DrawLines(&p,pts.begin(),(int)pts.size());};
   auto line=[&](int a,int b,int c,int d){v.DrawLine(&p,a,b,c,d);};
   auto box=[&](int a,int b,int c,int d){v.DrawRectangle(&p,a,b,c,d);};
   auto ring=[&](int a,int b,int r){v.DrawEllipse(&p,a-r,b-r,2*r,2*r);};
   auto dot=[&](int a,int b,int r){v.FillEllipse(&fill,a-r,b-r,2*r,2*r);};
   switch(i){
    case 0:ring(12,12,9);line(8,12,16,12);line(12,8,12,16);break;
    case 1:path({{3,18},{3,5},{10,5},{12,8},{20,8},{20,10}});path({{3,19},{6,11},{22,11},{19,19},{3,19}});break;
    case 2:path({{4,3},{17,3},{21,7},{21,21},{3,21},{3,3},{5,3}});box(8,3,7,6);box(7,14,10,7);break;
    case 3:case 4:case 5:case 6:case 7:case 8:{
     int d=i<6?-1:1;
     for(int k=0;k<(i%3==1?2:1);k++){
      int a=12+d*(i%3==1?6*k:3);
      path({{a-6*d,6},{a,12},{a-6*d,18}});
     }
     if(i%3==0)line(12+7*d,5,12+7*d,19);break;}
    case 9:v.DrawArc(&p,4,4,16,16,-140,290);path({{3,3},{3,9},{9,9}});break;
    case 10:box(6,5,3,14);box(15,5,3,14);break;
    case 11:ring(9,8,4);v.DrawArc(&p,2,14,14,13,190,160);v.DrawArc(&p,13,4,7,8,-90,180);v.DrawArc(&p,10,14,12,12,-80,70);break;
    case 12:box(5,5,14,14);box(9,9,6,6);for(int k:{9,15})for(int a:{2,19}){line(k,a,k,a+3);line(a,k,a+3,k);}break;
    case 13:ring(12,13,8);line(10,2,14,2);line(12,5,12,2);path({{12,8},{12,13},{16,15}});break;
    case 14:case 22:path({{3,9},{7,9},{12,5},{12,19},{7,15},{3,15},{3,9}});
     if(i==14){v.DrawArc(&p,11,4,10,16,-70,140);v.DrawArc(&p,11,8,6,8,-65,130);}
     else{line(16,9,21,14);line(21,9,16,14);}break;
    case 15:line(10,3,7,21);line(17,3,14,21);line(4,9,21,9);line(3,15,20,15);break;
    case 16:case 23:case 24:v.DrawBezier(&p,2,12,7,3,17,3,22,12);v.DrawBezier(&p,2,12,7,21,17,21,22,12);ring(12,12,3);if(i==23)line(4,3,20,21);if(i==24)line(9,21,15,21);break;
    case 17:box(3,4,18,16);line(12,4,12,20);line(6,9,9,9);line(15,9,18,9);line(6,13,9,13);break;
    case 18:path({{3,7},{8,3},{10,6},{14,6},{16,3},{21,7},{19,12},{17,11},{17,21},{7,21},{7,11},{5,12},{3,7}});break;
    case 19:ring(12,12,7);dot(12,12,2);line(12,2,12,5);line(12,19,12,22);line(2,12,5,12);line(19,12,22,12);break;
    case 20:ring(12,12,9);dot(12,8,1);line(12,12,12,16);break;
    case 21:path({{7,4},{20,12},{7,20},{7,4}});break;
   }
  }
  g.SetInterpolationMode(InterpolationModeHighQualityBicubic);g.DrawImage(slot.get(),x,y,22,22);
 }
};
ButtonImages* buttons;
