#pragma once
// Original 40x40 monoline drawings. Coordinates relative to each card.
inline void emblem(HDC dc,int cx,int cy,int i,COLORREF color){
 auto pen=CreatePen(PS_SOLID,2,color);auto old=SelectObject(dc,pen);
 auto fill=SelectObject(dc,GetStockObject(HOLLOW_BRUSH));
 auto path=[&](std::initializer_list<POINT> p){Polyline(dc,p.begin(),int(p.size()));};
 auto ring=[&](int x,int y,int r){Ellipse(dc,x-r,y-r,x+r+1,y+r+1);};
 POINT origin;SetViewportOrgEx(dc,cx-20,cy-20,&origin);
 auto bullet=[&](int x){path({{x-4,34},{x-4,14},{x,6},{x+4,14},{x+4,34},{x-4,34}});path({{x-4,16},{x+4,16}});path({{x-4,30},{x+4,30}});};
 auto cross=[&](){path({{20,13},{20,27}});path({{13,20},{27,20}});};
 switch(i){
 case 1:ring(20,20,14);ring(20,20,3);path({{20,0},{20,11}});path({{20,29},{20,40}});path({{0,20},{11,20}});path({{29,20},{40,20}});break;
 case 2:bullet(20);path({{6,11},{10,15}});path({{34,11},{30,15}});path({{20,0},{20,3}});break;
 case 3:bullet(14);bullet(26);path({{0,25},{6,31},{0,37}});path({{40,25},{34,31},{40,37}});break;
 case 4:Arc(dc,4,4,36,36,37,18,31,31);path({{29,21},{30,32},{39,30}});bullet(19);break;
 case 5:for(int x:{3,17})path({{x,6},{x+8,6},{x+20,20},{x+8,34},{x,34},{x+12,20},{x,6}});break;
 case 6:path({{0,21},{10,21},{15,10},{21,35},{26,4},{30,21},{40,21}});break;
 case 7:path({{20,1},{6,22},{6,29},{13,37},{27,37},{34,29},{34,22},{20,1}});path({{13,23},{13,27},{17,31}});break;
 case 8:path({{20,36},{3,19},{3,11},{8,6},{15,6},{20,11},{25,6},{32,6},{37,11},{37,19},{20,36}});cross();break;
 case 9:Arc(dc,3,5,37,35,3,20,37,20);path({{1,20},{39,20}});for(int x:{10,20,30})path({{x,15},{x+2,10},{x,5}});break;
 case 10:path({{4,5},{20,2},{36,5},{34,24},{20,38},{6,24},{4,5}});cross();break;
 case 11:ring(26,6,4);path({{5,19},{13,11},{23,13},{16,24},{27,27},{31,38}});path({{19,18},{11,32},{1,32}});path({{23,13},{29,20},{38,14}});break;
 case 12:path({{1,20},{11,10},{20,7},{29,10},{39,20},{29,30},{20,33},{11,30},{1,20}});ring(20,20,8);ring(20,20,3);break;
 case 13:ring(20,20,17);ring(20,20,13);path({{26,14},{14,14},{14,20},{26,20},{26,26},{14,26}});path({{20,10},{20,30}});break;
 case 14:path({{2,38},{4,30},{19,15},{19,7},{27,1},{26,11},{30,15},{39,12},{34,21},{25,21},{10,36},{2,38}});break;
 case 15:bullet(10);bullet(20);bullet(30);break;
 case 16:path({{2,12},{25,12},{25,31},{2,31},{2,12},{14,22},{25,12}});path({{30,14},{40,14}});path({{30,21},{37,21}});path({{30,28},{35,28}});break;
 case 17:Rectangle(dc,2,7,39,35);Rectangle(dc,13,2,28,7);cross();break;
 case 18:ring(20,20,17);path({{20,7},{20,20},{30,24}});path({{7,20},{10,20}});path({{20,30},{20,33}});break;
 case 19:path({{2,20},{6,12},{13,12},{27,28},{34,28},{38,20},{34,12},{27,12},{13,28},{6,28},{2,20}});break;
 case 20:path({{2,3},{12,15},{28,15},{38,3},{35,22},{28,35},{12,35},{5,22},{2,3}});path({{10,20},{17,24}});path({{30,20},{23,24}});path({{15,30},{25,30}});break;
 }
 SetViewportOrgEx(dc,origin.x,origin.y,nullptr);SelectObject(dc,fill);SelectObject(dc,old);DeleteObject(pen);
}
