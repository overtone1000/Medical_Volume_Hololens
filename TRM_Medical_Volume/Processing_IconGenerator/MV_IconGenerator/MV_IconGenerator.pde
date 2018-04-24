PGraphics icon_base;
PGraphics icon_focused;
PGraphics icon_pressed;
PGraphics icon_toggledon;
PGraphics icon_toggledon_focused;
PGraphics icon_toggledon_pressed;

PGraphics thisicon;

PFont font;

static final int icon_size=400;
static final float icon_draw_scale_factor=0.25f;
static final int border_thickness=20;
static final int text_buffer=20;
final color border=color(255, 255, 255, 255);
final color background=color(102, 24, 102, 255);
final color background_pressed=color(216, 106, 216, 255);
final color text_color=color(255,255,255,255);
final color toggled_on=color(66,134,244);
final color toggled_on_pressed=color(168, 194, 237);
int current_word=0;

static final char new_line = '\n';
static final String[] icon_words={
"Interaction" + new_line + "Mode",
"None",
"Move",
"Scale",
"Window",
"Rotate",
"Perspective",
"Face" + new_line + "Me",
"Lock",
"Scale",
"Save",
"Load"
};
String[] filenames;

float text_size=1.0f;
void settings()
{
  size(icon_size,icon_size, P2D); 
}

void setup()
{ 
  filenames = new String[icon_words.length];
  for(int n=0;n<icon_words.length;n++)
  {
    filenames[n]=icon_words[n].replace(new_line,'_');
  }
  font = loadFont("MyanmarText-48.vlw");
  
  icon_base = createGraphics(icon_size, icon_size, P2D);
  icon_focused = createGraphics(icon_size, icon_size, P2D);
  icon_pressed = createGraphics(icon_size, icon_size, P2D);
  icon_toggledon = createGraphics(icon_size, icon_size, P2D);
  icon_toggledon_focused = createGraphics(icon_size, icon_size, P2D);
  icon_toggledon_pressed = createGraphics(icon_size, icon_size, P2D);
  
  thisicon = createGraphics(icon_size, icon_size, P2D);
  
  icon_base.beginDraw();
  icon_base.background(0,0,0,0);
  icon_base.stroke(background);
  icon_base.fill(background);
  icon_base.ellipse(icon_size/2.0f,icon_size/2.0f,icon_size,icon_size);
  icon_base.endDraw();
  
  icon_toggledon.beginDraw();
  icon_toggledon.background(0,0,0,0);
  icon_toggledon.background(0,0,0,0);
  icon_toggledon.stroke(toggled_on);
  icon_toggledon.fill(toggled_on);
  icon_toggledon.ellipse(icon_size/2.0f,icon_size/2.0f,icon_size,icon_size);
  icon_toggledon.endDraw();
  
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
  
  icon_toggledon_focused.beginDraw();
  icon_toggledon_focused.background(0,0,0,0);
  for(int n=0;n<=border_thickness;n++)
  {
    float lerpval=(float)n/(float)border_thickness;
    color current_color=lerpColor(border,toggled_on,lerpval);
    icon_toggledon_focused.stroke(current_color);
    icon_toggledon_focused.fill(current_color);
    icon_toggledon_focused.ellipse(icon_size/2.0f,icon_size/2.0f,icon_size-n,icon_size-n);
  }
  icon_toggledon_focused.endDraw();
  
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
  
  icon_toggledon_pressed.beginDraw();
  icon_toggledon_pressed.background(0,0,0,0);
   for(int n=0;n<=border_thickness;n++)
  {
    float lerpval=(float)n/(float)border_thickness;
    color current_color=lerpColor(border,toggled_on_pressed,lerpval);
    icon_toggledon_pressed.stroke(current_color);
    icon_toggledon_pressed.fill(current_color);
    icon_toggledon_pressed.ellipse(icon_size/2.0f,icon_size/2.0f,icon_size-n,icon_size-n);
  }
  icon_toggledon_pressed.endDraw();
}

float text_diameter(String str, int lines)
{
  return pow(pow(textWidth(str),2)+pow(lines*(textAscent()+textDescent()),2),0.5); 
}

void draw() {
  background(0,0,0,0);
  
  float desired_text_size=(icon_size-border_thickness*2-text_buffer*2);
  
  int lines = 1;
  int current_char = 0;
  while(icon_words[current_word].indexOf(new_line,current_char)>-1)
  {
    lines++;
    current_char=icon_words[current_word].indexOf(new_line,current_char)+1;
  }
  
  textSize(text_size);
  while(text_diameter(icon_words[current_word], lines)<desired_text_size)
  {
    text_size=text_size*1.01;
    textSize(text_size);
  }
  while(text_diameter(icon_words[current_word], lines)>desired_text_size)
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
  thisicon.save("Icons\\" + filenames[current_word] + "_base.png");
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
  thisicon.save("Icons\\" + filenames[current_word] + "_focused.png");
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
  thisicon.save("Icons\\" + filenames[current_word] + "_pressed.png");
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
  thisicon.save("Icons\\" + filenames[current_word] + "_toggledon.png");
  image(thisicon,row*icon_size*icon_draw_scale_factor,col*icon_size*icon_draw_scale_factor,icon_size*icon_draw_scale_factor,icon_size*icon_draw_scale_factor);
  row = 0;
  col ++;
  
  thisicon.beginDraw();
  thisicon.background(0,0,0,0);
  thisicon.image(icon_toggledon_focused,0,0);
  thisicon.stroke(text_color);
  thisicon.fill(text_color);
  thisicon.textFont(font);
  thisicon.textSize(text_size);
  thisicon.textAlign(CENTER, CENTER);  
  thisicon.rectMode(CENTER);
  thisicon.text(icon_words[current_word],icon_size/2.0f,icon_size/2.0f);
  thisicon.endDraw();
  thisicon.save("Icons\\" + filenames[current_word] + "_toggledon_focused.png");
  image(thisicon,row*icon_size*icon_draw_scale_factor,col*icon_size*icon_draw_scale_factor,icon_size*icon_draw_scale_factor,icon_size*icon_draw_scale_factor);
  row ++;
  
  thisicon.beginDraw();
  thisicon.background(0,0,0,0);
  thisicon.image(icon_toggledon_pressed,0,0);
  thisicon.stroke(text_color);
  thisicon.fill(text_color);
  thisicon.textFont(font);
  thisicon.textSize(text_size);
  thisicon.textAlign(CENTER, CENTER);  
  thisicon.rectMode(CENTER);
  thisicon.text(icon_words[current_word],icon_size/2.0f,icon_size/2.0f);
  thisicon.endDraw();
  thisicon.save("Icons\\" + filenames[current_word] + "_toggledon_pressed.png");
  image(thisicon,row*icon_size*icon_draw_scale_factor,col*icon_size*icon_draw_scale_factor,icon_size*icon_draw_scale_factor,icon_size*icon_draw_scale_factor);
  
  current_word++;
  if(current_word>=icon_words.length)
  {
    exit();
  }
}
