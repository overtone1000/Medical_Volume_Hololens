PGraphics icon_base;
PGraphics icon_focused;
PGraphics icon_pressed;
PGraphics icon_toggledon;

PGraphics thisicon;

PFont font;

static final int icon_size=400;
static final float icon_draw_scale_factor=0.25f;
static final int border_thickness=20;
static final int text_buffer=40;
final color border=color(255, 255, 255, 255);
final color background=color(102, 24, 102, 255);
final color background_pressed=color(216, 106, 216, 255);
final color text_color=color(255,255,255,255);
final color toggled_on=color(66,134,244);
int current_word=0;
static final String[] icon_words={"Move","Scale","Window","Rotate"};
float text_size=1.0f;
void settings()
{
  size(icon_size,icon_size, P2D); 
}

void setup()
{ 
  font = loadFont("MyanmarText-48.vlw");
  
  icon_base = createGraphics(icon_size, icon_size, P2D);
  icon_focused = createGraphics(icon_size, icon_size, P2D);
  icon_pressed = createGraphics(icon_size, icon_size, P2D);
  icon_toggledon = createGraphics(icon_size, icon_size, P2D);
  
  thisicon = createGraphics(icon_size, icon_size, P2D);
  
  icon_base.beginDraw();
  icon_base.background(0,0,0,0);
  icon_base.stroke(background);
  icon_base.fill(background);
  icon_base.ellipse(icon_size/2.0f,icon_size/2.0f,icon_size,icon_size);
  icon_base.endDraw();
  
  icon_focused.beginDraw();
  icon_focused.background(0,0,0,0);
  for(int n=0;n<=border_thickness;n++)
  {
    float lerpval=(float)n/(float)border_thickness;
    color current_color=lerpColor(border,background,lerpval);
    icon_focused.stroke(current_color);
    icon_focused.fill(current_color);
    icon_focused.ellipse(icon_size/2.0f,icon_size/2.0f,icon_size-n,icon_size-n);
  }
  icon_focused.endDraw();
  
  icon_pressed.beginDraw();
  icon_pressed.background(0,0,0,0);
   for(int n=0;n<=border_thickness;n++)
  {
    float lerpval=(float)n/(float)border_thickness;
    color current_color=lerpColor(border,background_pressed,lerpval);
    icon_pressed.stroke(current_color);
    icon_pressed.fill(current_color);
    icon_pressed.ellipse(icon_size/2.0f,icon_size/2.0f,icon_size-n,icon_size-n);
  }
  icon_pressed.endDraw();
  
  icon_toggledon.beginDraw();
  icon_toggledon.background(0,0,0,0);
   for(int n=0;n<=border_thickness;n++)
  {
    float lerpval=(float)n/(float)border_thickness;
    color current_color=lerpColor(border,toggled_on,lerpval);
    icon_toggledon.stroke(current_color);
    icon_toggledon.fill(current_color);
    icon_toggledon.ellipse(icon_size/2.0f,icon_size/2.0f,icon_size-n,icon_size-n);
  }
  icon_toggledon.endDraw();
}

void draw() {
  background(0,0,0,0);
  
  float desired_text_size=(icon_size-border_thickness*2-text_buffer*2);
  
  textSize(text_size);
  while(textWidth(icon_words[current_word])<desired_text_size)
  {
    text_size=text_size*1.01;
    textSize(text_size);
  }
  while(textWidth(icon_words[current_word])>desired_text_size)
  {
    text_size=text_size/1.01;
    textSize(text_size);
  }
  
  int row = 0;
  int col = 0;
  
  thisicon.beginDraw();
  thisicon.background(0,0,0,0);
  thisicon.image(icon_base,0,0);
  thisicon.stroke(text_color);
  thisicon.fill(text_color);
  thisicon.textFont(font);
  thisicon.textSize(text_size);
  thisicon.textAlign(CENTER, CENTER);
  thisicon.rectMode(CENTER);
  thisicon.text(icon_words[current_word],icon_size/2.0f,icon_size/2.0f);
  thisicon.endDraw();
  thisicon.save("Icons\\" + icon_words[current_word] + "_base.png");
  image(thisicon,row*icon_size*icon_draw_scale_factor,col*icon_size*icon_draw_scale_factor,icon_size*icon_draw_scale_factor,icon_size*icon_draw_scale_factor);
  row ++;
  
  thisicon.beginDraw();
  thisicon.background(0,0,0,0);
  thisicon.image(icon_focused,0,0);
  thisicon.stroke(text_color);
  thisicon.fill(text_color);
  thisicon.textFont(font);
  thisicon.textSize(text_size);
  thisicon.textAlign(CENTER, CENTER);
  thisicon.rectMode(CENTER);
  thisicon.text(icon_words[current_word],icon_size/2.0f,icon_size/2.0f);
  thisicon.endDraw();
  thisicon.save("Icons\\" + icon_words[current_word] + "_focused.png");
  image(thisicon,row*icon_size*icon_draw_scale_factor,col*icon_size*icon_draw_scale_factor,icon_size*icon_draw_scale_factor,icon_size*icon_draw_scale_factor);
  row =0;
  col ++;
  
  thisicon.beginDraw();
  thisicon.background(0,0,0,0);
  thisicon.image(icon_pressed,0,0);
  thisicon.stroke(text_color);
  thisicon.fill(text_color);
  thisicon.textFont(font);
  thisicon.textSize(text_size);
  thisicon.textAlign(CENTER, CENTER);  
  thisicon.rectMode(CENTER);
  thisicon.text(icon_words[current_word],icon_size/2.0f,icon_size/2.0f);
  thisicon.endDraw();
  thisicon.save("Icons\\" + icon_words[current_word] + "_pressed.png");
  image(thisicon,row*icon_size*icon_draw_scale_factor,col*icon_size*icon_draw_scale_factor,icon_size*icon_draw_scale_factor,icon_size*icon_draw_scale_factor);
  row ++;
  
  thisicon.beginDraw();
  thisicon.background(0,0,0,0);
  thisicon.image(icon_toggledon,0,0);
  thisicon.stroke(text_color);
  thisicon.fill(text_color);
  thisicon.textFont(font);
  thisicon.textSize(text_size);
  thisicon.textAlign(CENTER, CENTER);  
  thisicon.rectMode(CENTER);
  thisicon.text(icon_words[current_word],icon_size/2.0f,icon_size/2.0f);
  thisicon.endDraw();
  thisicon.save("Icons\\" + icon_words[current_word] + "_toggledon.png");
  image(thisicon,row*icon_size*icon_draw_scale_factor,col*icon_size*icon_draw_scale_factor,icon_size*icon_draw_scale_factor,icon_size*icon_draw_scale_factor);
  
  current_word++;
  if(current_word>=icon_words.length)
  {
    exit();
  }
}
