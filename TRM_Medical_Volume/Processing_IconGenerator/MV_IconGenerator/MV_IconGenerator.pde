PGraphics icon_base;
PGraphics icon_focused;
PGraphics icon_pressed;
PGraphics icon_toggledon;

PGraphics thisicon_base;
PGraphics thisicon_focused;
PGraphics thisicon_pressed;
PGraphics thisicon_toggledon;

PFont font;

static final int icon_size=400;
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
  size(icon_size*3,icon_size, P2D); 
}

void setup()
{ 
  font = loadFont("MyanmarText-48.vlw");
  
  icon_base = createGraphics(icon_size, icon_size, P2D);
  icon_focused = createGraphics(icon_size, icon_size, P2D);
  icon_pressed = createGraphics(icon_size, icon_size, P2D);
  icon_toggledon = createGraphics(icon_size, icon_size, P2D);
  
  thisicon_base = createGraphics(icon_size, icon_size, P2D);
  thisicon_focused = createGraphics(icon_size, icon_size, P2D);
  thisicon_pressed = createGraphics(icon_size, icon_size, P2D);
  thisicon_toggledon = createGraphics(icon_size, icon_size, P2D);
  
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
  
  thisicon_base.beginDraw();
  thisicon_base.background(0,0,0,0);
  thisicon_base.image(icon_base,0,0);
  thisicon_base.stroke(text_color);
  thisicon_base.fill(text_color);
  thisicon_base.textFont(font);
  thisicon_base.textSize(text_size);
  thisicon_base.textAlign(CENTER, CENTER);
  thisicon_base.rectMode(CENTER);
  thisicon_base.text(icon_words[current_word],icon_size/2.0f,icon_size/2.0f);
  thisicon_base.endDraw();
  
  thisicon_focused.beginDraw();
  thisicon_focused.background(0,0,0,0);
  thisicon_focused.image(icon_focused,0,0);
  thisicon_focused.stroke(text_color);
  thisicon_focused.fill(text_color);
  thisicon_focused.textFont(font);
  thisicon_focused.textSize(text_size);
  thisicon_focused.textAlign(CENTER, CENTER);
  thisicon_focused.rectMode(CENTER);
  thisicon_focused.text(icon_words[current_word],icon_size/2.0f,icon_size/2.0f);
  thisicon_focused.endDraw();
  
  thisicon_pressed.beginDraw();
  thisicon_pressed.background(0,0,0,0);
  thisicon_pressed.image(icon_pressed,0,0);
  thisicon_pressed.stroke(text_color);
  thisicon_pressed.fill(text_color);
  thisicon_pressed.textFont(font);
  thisicon_pressed.textSize(text_size);
  thisicon_pressed.textAlign(CENTER, CENTER);  
  thisicon_pressed.rectMode(CENTER);
  thisicon_pressed.text(icon_words[current_word],icon_size/2.0f,icon_size/2.0f);
  thisicon_pressed.endDraw();
  
  thisicon_toggledon.beginDraw();
  thisicon_toggledon.background(0,0,0,0);
  thisicon_toggledon.image(icon_toggledon,0,0);
  thisicon_toggledon.stroke(text_color);
  thisicon_toggledon.fill(text_color);
  thisicon_toggledon.textFont(font);
  thisicon_toggledon.textSize(text_size);
  thisicon_toggledon.textAlign(CENTER, CENTER);  
  thisicon_toggledon.rectMode(CENTER);
  thisicon_toggledon.text(icon_words[current_word],icon_size/2.0f,icon_size/2.0f);
  thisicon_toggledon.endDraw();
  
  image(thisicon_base, 0, 0);
  image(thisicon_focused,icon_size,0);
  image(thisicon_pressed,icon_size*2.0,0);
  image(thisicon_toggledon,icon_size*3.0,0);
  
  thisicon_base.save("Icons\\" + icon_words[current_word] + "_base.png");
  thisicon_focused.save("Icons\\" + icon_words[current_word] + "_focused.png");
  thisicon_pressed.save("Icons\\" + icon_words[current_word] + "_pressed.png");
  thisicon_toggledon.save("Icons\\" + icon_words[current_word] + "_toggledon.png");
  
  current_word++;
  if(current_word>=icon_words.length)
  {
    exit();
  }
}