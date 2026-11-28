#pragma once
#include <initializer_list>
namespace zero_menu {
void navigationIcon(ImDrawList* draw,int section,ImVec2 centre,float size,ImU32 color) {
    const float unit=size/24.0f;
    const auto point=[&](float x,float y){return ImVec2{centre.x+(x-12)*unit,centre.y+(y-12)*unit};};
    const auto line=[&](float x,float y,float x2,float y2){draw->AddLine(point(x,y),point(x2,y2),color,2*unit);};
    const auto circle=[&](float x,float y,float radius){draw->AddCircle(point(x,y),radius*unit,color,24,2*unit);};
    const auto rect=[&](float x,float y,float w,float h,float r){draw->AddRect(point(x,y),point(x+w,y+h),color,r*unit,0,2*unit);};
    const auto poly=[&](std::initializer_list<ImVec2> points){
        bool first=true;ImVec2 previous{};
        for(auto p:points){auto current=point(p.x,p.y);if(!first)draw->AddLine(previous,current,color,2*unit);first=false;previous=current;}
    };
    switch(section) {
    case 11:circle(12,12,7);circle(12,12,2);line(12,1,12,6);line(12,18,12,23);line(1,12,6,12);line(18,12,23,12);break;
    case 12:poly({{2,12},{6,6},{12,4},{18,6},{22,12},{18,18},{12,20},{6,18},{2,12}});circle(12,12,4);break;
    case 13:poly({{8,6},{2,12},{8,18}});poly({{16,6},{22,12},{16,18}});line(14,3,10,21);break;
    case 14:poly({{3,7},{3,20},{21,20},{21,7},{12,7},{9,4},{3,4},{3,7}});break;
    case 15:for(int y=6;y<=18;y+=6){circle(4,float(y),.8f);line(8,float(y),21,float(y));}break;
    case 0:line(3,8,11.5f,8);circle(15,8,2.5f);line(18.5f,8,21,8);line(3,16,5.5f,16);circle(9,16,2.5f);line(12.5f,16,21,16);break;
    case 1:circle(12,6,3);line(12,9,12,19);line(6,12,18,12);line(12,19,7,22);line(12,19,17,22);break;
    case 2:poly({{12,3},{13.8f,10.2f},{21,12},{13.8f,13.8f},{12,21},{10.2f,13.8f},{3,12},{10.2f,10.2f},{12,3}});line(19,3,19,6);line(17.5f,4.5f,20.5f,4.5f);break;
    case 3:line(12,21,12,8);poly({{12,15},{5,11},{3,4},{10,6},{12,11},{15,5},{21,3},{20,11},{12,16}});break;
    case 4:case 7:poly({{12,2.5f},{20.5f,7},{20.5f,17},{12,21.5f},{3.5f,17},{3.5f,7},{12,2.5f}});poly({{3.5f,7},{12,11.5f},{20.5f,7}});line(12,11.5f,12,21.5f);break;
    case 5:poly({{4,7},{8,3},{12,7},{16,3},{20,7},{19,17},{12,22},{5,17},{4,7}});circle(8,12,1);circle(16,12,1);line(10,17,14,17);break;
    case 6:rect(8,2.5f,8,7,2);circle(10.5f,6,.9f);circle(13.5f,6,.9f);rect(7,11,10,9,2);poly({{7,13},{3,11},{3,15},{7,16.5f}});poly({{17,13},{21,11},{21,15},{17,16.5f}});break;
    case 8:circle(12,12,9.5f);poly({{16,8},{13.5f,13.5f},{8,16},{10.5f,10.5f},{16,8}});break;
    case 9:line(4,20,4,17);line(9,20,9,13);line(14,20,14,9);line(19,20,19,4);break;
    default:rect(3,3,7,7,1.5f);rect(14,3,7,7,1.5f);rect(3,14,7,7,1.5f);rect(14,14,7,7,1.5f);break;
    }
}

}
