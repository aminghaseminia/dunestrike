// renderhud.cpp: HUD rendering

#include "cube.h"

void drawicon(Texture *tex, float x, float y, float s, int col, int row, float ts)
{
    if(tex && tex->xs == tex->ys) quad(tex->id, x, y, s, ts*col, ts*row, ts);
}

inline void turn_on_transparency(int alpha = 255)
{
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4ub(255, 255, 255, alpha);
}

void drawequipicon(float x, float y, int col, int row)
{
    static Texture *tex = NULL;
    if(!tex) tex = textureload("packages/misc/items.png", 3);
    if(tex)
    {
        turn_on_transparency();
        drawicon(tex, x, y, 120, col, row, 1/4.0f);
        glDisable(GL_BLEND);
    }
}

VARP(radarentsize, 4, 12, 64);

void drawradaricon(float x, float y, float s, int col, int row)
{
    static Texture *tex = NULL;
    if(!tex) tex = textureload("packages/misc/radaricons.png", 3);
    if(tex)
    {
        glEnable(GL_BLEND);
        drawicon(tex, x, y, s, col, row, 1/4.0f);
        glDisable(GL_BLEND);
    }
}

void drawctficon(float x, float y, float s, int col, int row, float ts, int alpha)
{
    static Texture *ctftex = NULL, *htftex = NULL, *ktftex = NULL;
    if(!ctftex) ctftex = textureload("packages/misc/ctficons.png", 3);
    if(!htftex) htftex = textureload("packages/misc/htficons.png", 3);
    if(!ktftex) ktftex = textureload("packages/misc/ktficons.png", 3);
    glColor4ub(255, 255, 255, alpha);
    if(m_htf)
    {
        if(htftex) drawicon(htftex, x, y, s, col, row, ts);
    }
    else if(m_ktf)
    {
        if(ktftex) drawicon(ktftex, x, y, s, col, row, ts);
    }
    else
    {
        if(ctftex) drawicon(ctftex, x, y, s, col, row, ts);
    }
}

VARP(votealpha, 0, 255, 255);
void drawvoteicon(float x, float y, int col, int row, bool noblend)
{
    static Texture *tex = NULL;
    if(!tex) tex = textureload("packages/misc/voteicons.png", 3);
    if(tex)
    {
        if(noblend) glDisable(GL_BLEND);
        else turn_on_transparency(votealpha); // if(transparency && !noblend)
        drawicon(tex, x, y, 240, col, row, 1/2.0f);
        if(noblend) glEnable(GL_BLEND);
    }
}

VARP(crosshairsize, 0, 15, 50);
VARP(showbuild, 0, 1, 1);       // draw DS_BUILD in the HUD corner (see AGENTS.md)
VARP(showstats, 0, 1, 2);
VARP(crosshairfx, 0, 1, 3);
VARP(crosshairteamsign, 0, 1, 1);
VARP(hideradar, 0, 0, 1);
VARP(hidecompass, 0, 0, 1);
VARP(hideteam, 0, 0, 1);
VARP(hideteamscorehud, 0, 0, 1);
VARP(flagscorehudtransparency, 0, 2, 2);
VARP(hideeditinfopanel, 0, 0, 1);
VARP(hidevote, 0, 0, 2);
VARP(hidehudmsgs, 0, 0, 1);
VARP(hidehudequipment, 0, 0, 1);
VARP(hideconsole, 0, 0, 1);
VARP(hidespecthud, 0, 0, 1);
VAR(showmap, 0, 0, 1);
VARP(editinfopanelmillis, 5, 80, 2000);

void drawscope(bool preload)
{
    static Texture *scopetex = NULL;
    if(!scopetex) scopetex = textureload("packages/misc/scope.png", 3);
    if(preload) return;
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glBindTexture(GL_TEXTURE_2D, scopetex->id);
    glColor3ub(255, 255, 255);

    // figure out the bounds of the scope given the desired aspect ratio
    int scopecenterfix = 2; // center the 512x512 scope image
    float sz = min(VIRTW, VIRTH),
          x1 = VIRTW/2 - sz/2 + scopecenterfix,
          x2 = VIRTW/2 + sz/2,
          y1 = VIRTH/2 - sz/2,
          y2 = VIRTH/2 + sz/2,
          border = (512 - 64*2)/512.0f;

    // draw center viewport
    glBegin(GL_TRIANGLE_FAN);
    glTexCoord2f(0.5f, 0.5f);
    glVertex2f(x1 + 0.5f*sz, y1 + 0.5f*sz);
    loopi(8+1)
    {
        float c = 0.5f*(1 + border*cosf(i*PI2/8.0f)), s = 0.5f*(1 + border*sinf(i*PI2/8.0f));
        glTexCoord2f(c, s);
        glVertex2f(x1 + c*sz, y1 + s*sz);
    }
    glEnd();

    glDisable(GL_BLEND);

    // draw outer scope
    glBegin(GL_TRIANGLE_STRIP);
    loopi(8+1)
    {
        float c = 0.5f*(1 + border*cosf(i*PI2/8.0f)), s = 0.5f*(1 + border*sinf(i*PI2/8.0f));
        glTexCoord2f(c, s);
        glVertex2f(x1 + c*sz, y1 + s*sz);
        c = c < 0.4f ? 0 : (c > 0.6f ? 1 : 0.5f);
        s = s < 0.4f ? 0 : (s > 0.6f ? 1 : 0.5f);
        glTexCoord2f(c, s);
        glVertex2f(x1 + c*sz, y1 + s*sz);
    }
    glEnd();

    // fill unused space with border texels
    if(x1 > 0 || x2 < VIRTW || y1 > 0 || y2 < VIRTH)
    {
        glBegin(GL_TRIANGLE_STRIP);
        glTexCoord2f(0, 0); glVertex2f(0,  0);
        glTexCoord2f(0, 0); glVertex2f(x1, y1);
        glTexCoord2f(0, 1); glVertex2f(0,  VIRTH);
        glTexCoord2f(0, 1); glVertex2f(x1, y2);

        glTexCoord2f(1, 1); glVertex2f(VIRTW, VIRTH);
        glTexCoord2f(1, 1); glVertex2f(x2, y2);
        glTexCoord2f(1, 0); glVertex2f(VIRTW, 0);
        glTexCoord2f(1, 0); glVertex2f(x2, y1);

        glTexCoord2f(0, 0); glVertex2f(0,  0);
        glTexCoord2f(0, 0); glVertex2f(x1, y1);
        glEnd();
    }

    glEnable(GL_BLEND);
}

const char *crosshairnames[CROSSHAIR_NUM + 1];  // filled in main.cpp
Texture *crosshairs[CROSSHAIR_NUM] = { NULL }; // weapon specific crosshairs

Texture *loadcrosshairtexture(const char *c)
{
    defformatstring(p)("packages/crosshairs/%s", behindpath(c));
    Texture *crosshair = textureload(p, 3);
    if(crosshair==notexture) crosshair = textureload("packages/crosshairs/default.png", 3);
    return crosshair;
}

void loadcrosshair(const char *type, const char *filename)
{
    int index = CROSSHAIR_DEFAULT;
    if(!*filename)
    {   // special form: loadcrosshair filename   // short for "loadcrosshair default filename"
        if(strcasecmp(type, "reset")) filename = type;
        else
        { // "loadcrosshair reset" does exactly that
            filename = "default.png";
            crosshairs[CROSSHAIR_TEAMMATE] = loadcrosshairtexture("teammate.png");
            crosshairs[CROSSHAIR_SCOPE] = loadcrosshairtexture("red_dot.png");
        }
    }
    else if(strchr(type, '.'))
    {   // old syntax "loadcrosshair filename type", remove this in 2020
        const char *oldcrosshairnames[CROSSHAIR_NUM + 1] = { "default", "teammate", "scope", "knife", "pistol", "carbine", "shotgun", "smg", "sniper", "ar", "grenades", "akimbo", "" };
        index = getlistindex(filename, oldcrosshairnames, false, 0);
        if(index > 2) index -= 3;
        else index += NUMGUNS;
        filename = type;
    }
    else
    {   // new syntax with proper gun names
        index = getlistindex(type, crosshairnames, false, CROSSHAIR_DEFAULT);
    }
    if(index == CROSSHAIR_DEFAULT)
    {
        loopi(CROSSHAIR_NUM) if(i != CROSSHAIR_TEAMMATE && i != CROSSHAIR_SCOPE) crosshairs[i] = loadcrosshairtexture(filename);
    }
    else
    {
        crosshairs[index] = loadcrosshairtexture(filename);
    }
}

COMMAND(loadcrosshair, "ss");

VARP(cscrosshair, 0, 0, 1);
VARP(cscrosshair_gap, -10, 4, 30);
VARP(cscrosshair_size, 1, 9, 50);
VARP(cscrosshair_thickness, 1, 2, 10);
VARP(cscrosshair_dot, 0, 0, 1);
VARP(cscrosshair_dynamic, 0, 1, 1);

static inline void draw_hud_rect(float x1, float y1, float x2, float y2)
{
    glBegin(GL_TRIANGLE_STRIP);
    glVertex2f(x1, y1);
    glVertex2f(x2, y1);
    glVertex2f(x1, y2);
    glVertex2f(x2, y2);
    glEnd();
}

void drawcrosshair(playerent *p, int n, color *c, float size)
{
    if (cleanedit && editmode) return;

    if(cscrosshair && n != CROSSHAIR_TEAMMATE && !(p && p->scoping))
    {
        glDisable(GL_TEXTURE_2D);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        float gap = (float)cscrosshair_gap;
        float length = (float)cscrosshair_size;
        float thickness = (float)cscrosshair_thickness;

        if(cscrosshair_dynamic && p)
        {
            float speed = hypotf(p->vel.x, p->vel.y);
            if(speed > 0.05f)
            {
                float movespread = min(speed * 32.0f, 18.0f);
                if(p->crouching) movespread *= 0.35f;
                if(!p->onfloor) movespread += 12.0f;
                gap += movespread;
            }
            if(p->weaponsel)
            {
                int curspread = p->weaponsel->dynspread();
                int defspread = max(1, (int)p->weaponsel->info.spread);
                float spread_diff = float(curspread - defspread);
                if(spread_diff > 0.0f)
                {
                    gap += min(spread_diff * 0.5f, 22.0f);
                }
            }
            if(p->crouching && speed <= 0.05f)
            {
                gap = max(1.0f, gap - 2.0f);
            }
        }

        float cx = VIRTW / 2.0f;
        float cy = VIRTH / 2.0f;
        float ht = thickness / 2.0f;

        float cr = 0.0f, cg = 1.0f, cb = 0.0f;
        if(c) { cr = c->r; cg = c->g; cb = c->b; }
        else if(crosshairfx == 1 || crosshairfx == 2)
        {
            if(!m_osok)
            {
                if(p->health <= 25) { cr = 1.0f; cg = 0.0f; cb = 0.0f; }
                else if(p->health <= 50) { cr = 1.0f; cg = 0.5f; cb = 0.0f; }
            }
        }

        // Draw 1px black outline for contrast
        glColor4f(0.0f, 0.0f, 0.0f, 0.85f);
        float ot = ht + 1.0f;
        draw_hud_rect(cx - gap - length - 1.0f, cy - ot, cx - gap + 1.0f, cy + ot);
        draw_hud_rect(cx + gap - 1.0f, cy - ot, cx + gap + length + 1.0f, cy + ot);
        draw_hud_rect(cx - ot, cy - gap - length - 1.0f, cx + ot, cy - gap + 1.0f);
        draw_hud_rect(cx - ot, cy + gap - 1.0f, cx + ot, cy + gap + length + 1.0f);

        if(cscrosshair_dot)
        {
            draw_hud_rect(cx - ht - 1.0f, cy - ht - 1.0f, cx + ht + 1.0f, cy + ht + 1.0f);
        }

        // Inner colored bars
        glColor4f(cr, cg, cb, 0.95f);
        draw_hud_rect(cx - gap - length, cy - ht, cx - gap, cy + ht);
        draw_hud_rect(cx + gap, cy - ht, cx + gap + length, cy + ht);
        draw_hud_rect(cx - ht, cy - gap - length, cx + ht, cy - gap);
        draw_hud_rect(cx - ht, cy + gap, cx + ht, cy + gap + length);

        if(cscrosshair_dot)
        {
            draw_hud_rect(cx - ht, cy - ht, cx + ht, cy + ht);
        }

        glEnable(GL_TEXTURE_2D);
        return;
    }

    Texture *crosshair = crosshairs[n];
    if(!crosshair)
    {
        crosshair = crosshairs[CROSSHAIR_DEFAULT];
        if(!crosshair) crosshair = crosshairs[CROSSHAIR_DEFAULT] = loadcrosshairtexture("default.png");
    }

    if(crosshair->bpp==32) glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    else glBlendFunc(GL_ONE, GL_ONE);
    glBindTexture(GL_TEXTURE_2D, crosshair->id);
    glColor3ub(255,255,255);
    if(c) glColor3f(c->r, c->g, c->b);
    else if(crosshairfx==1 || crosshairfx==2 || n==CROSSHAIR_TEAMMATE)
    {
        if(n==CROSSHAIR_TEAMMATE) glColor3ub(255, 0, 0);
        else if(!m_osok)
        {
            if(p->health<=25) glColor3ub(255,0,0);
            else if(p->health<=50) glColor3ub(255,128,0);
        }
    }
    float s = size>0 ? size : (float)(crosshairsize > 0 ? crosshairsize : 15);
    float dynamicscale = 1.0f;
    if((crosshairfx == 1 || crosshairfx == 3) && p && p->weaponsel)
    {
        int curspread = p->weaponsel->dynspread();
        int defspread = max(1, (int)p->weaponsel->info.spread);
        float ratio = float(curspread) / float(defspread);
        if(ratio < 0.75f) ratio = 0.75f;
        if(ratio > 2.2f) ratio = 2.2f;
        dynamicscale = ratio;
    }
    float chsize = s * dynamicscale * (n == CROSSHAIR_TEAMMATE ? 2.0f : 1.0f);
    glBegin(GL_TRIANGLE_STRIP);
    glTexCoord2f(0, 0); glVertex2f(VIRTW/2 - chsize, VIRTH/2 - chsize);
    glTexCoord2f(1, 0); glVertex2f(VIRTW/2 + chsize, VIRTH/2 - chsize);
    glTexCoord2f(0, 1); glVertex2f(VIRTW/2 - chsize, VIRTH/2 + chsize);
    glTexCoord2f(1, 1); glVertex2f(VIRTW/2 + chsize, VIRTH/2 + chsize);
    glEnd();
}

VARP(hidedamageindicator, 0, 0, 1);
VARP(damageindicatorsize, 0, 200, 10000);
VARP(damageindicatordist, 0, 500, 10000);
VARP(damageindicatortime, 1, 1000, 10000);
VARP(damageindicatoralpha, 1, 50, 100);
int damagedirections[8] = {0};
void *damageindicatorplayer = NULL;

struct dmg_indicator_hit {
    float angle;      // angle in degrees (0 = ahead, 90 = right, 180 = behind, 270 = left)
    int starttime;    // lastmillis when hit
    int expiretime;   // lastmillis when expired
};
#define MAX_DMG_INDICATORS 12
static dmg_indicator_hit dmg_indicator_hits[MAX_DMG_INDICATORS];
static int next_dmg_indicator = 0;

void updatedmgindicator(playerent *p, vec &attack)
{
    if(hidedamageindicator || !damageindicatorsize) return;
    vec dir = attack;
    dir.sub(p->o);
    float attacker_ang = dir.anglexy();
    float rel_ang = 180.0f - p->yaw - attacker_ang;
    while(rel_ang < 0.0f) rel_ang += 360.0f;
    while(rel_ang >= 360.0f) rel_ang -= 360.0f;

    dmg_indicator_hits[next_dmg_indicator].angle = rel_ang;
    dmg_indicator_hits[next_dmg_indicator].starttime = lastmillis;
    dmg_indicator_hits[next_dmg_indicator].expiretime = lastmillis + max(500, damageindicatortime);
    next_dmg_indicator = (next_dmg_indicator + 1) % MAX_DMG_INDICATORS;

    vec base_d = p->o;
    base_d.sub(attack);
    damagedirections[(int(742.5f - p->yaw - base_d.anglexy()) / 45) & 0x7] = lastmillis + damageindicatortime;
    damageindicatorplayer = p;
}

void drawdmgindicator(playerent *p)
{
    if(!damageindicatorsize || hidedamageindicator) return;
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_TEXTURE_2D);

    float base_radius = min(VIRTW, VIRTH) * 0.12f;
    float arc_thickness = 14.0f;
    float max_alpha = (damageindicatoralpha > 0 ? damageindicatoralpha : 75) / 100.0f;

    loopi(MAX_DMG_INDICATORS)
    {
        dmg_indicator_hit &hit = dmg_indicator_hits[i];
        if(!hit.expiretime || hit.expiretime <= lastmillis) continue;

        float total_dur = float(hit.expiretime - hit.starttime);
        if(total_dur <= 0.0f) continue;
        float progress = float(lastmillis - hit.starttime) / total_dur;
        if(progress < 0.0f || progress > 1.0f) continue;

        float alpha = (1.0f - progress * progress) * max_alpha;
        float radius = base_radius + progress * 24.0f;
        float r_inner = radius - arc_thickness * 0.5f;
        float r_outer = radius + arc_thickness * 0.5f;

        glPushMatrix();
        glTranslatef(VIRTW / 2.0f, VIRTH / 2.0f, 0);
        glRotatef(hit.angle, 0, 0, 1);

        const int SEGMENTS = 14;
        const float HALF_SPAN = 28.0f;
        glBegin(GL_TRIANGLE_STRIP);
        for(int s = 0; s <= SEGMENTS; s++)
        {
            float deg = -HALF_SPAN + (float(s) / SEGMENTS) * (HALF_SPAN * 2.0f);
            float rad = deg * RAD;
            float tip_factor = cosf((deg / HALF_SPAN) * (PI / 2.0f));
            float a = alpha * tip_factor;

            glColor4f(0.95f, 0.08f, 0.08f, a);
            glVertex2f(sinf(rad) * r_outer, -cosf(rad) * r_outer);

            glColor4f(0.80f, 0.02f, 0.02f, a * 0.4f);
            glVertex2f(sinf(rad) * r_inner, -cosf(rad) * r_inner);
        }
        glEnd();

        float chev_h = 10.0f;
        float chev_w = 12.0f;
        float chev_y = -r_outer - 2.0f;
        glBegin(GL_TRIANGLES);
        glColor4f(1.0f, 0.2f, 0.2f, alpha);
        glVertex2f(0.0f, chev_y - chev_h);
        glColor4f(0.8f, 0.05f, 0.05f, alpha * 0.6f);
        glVertex2f(-chev_w * 0.5f, chev_y);
        glVertex2f(chev_w * 0.5f, chev_y);
        glEnd();

        glPopMatrix();
    }
    glEnable(GL_TEXTURE_2D);
}

VARP(hidektfindicator, 0, 0, 1);
VARP(ktfindicatoralpha, 1, 70, 100);

void drawktfindicator(playerent *p)
{
    if(hidektfindicator || !m_ktf) return;
    vec flagpos(-1.0f, -1.0f, 0.0f);
    loopi(2)
    {
        flaginfo &f = flaginfos[i];
        if(f.state == CTFF_INBASE) flagpos = f.pos;
        else if(f.state == CTFF_STOLEN && f.actor && f.actor != p) flagpos = f.actor->o;
        else if(f.state == CTFF_DROPPED) flagpos = f.pos;
    }
    if(flagpos.x > 0 && flagpos.y > 0)
    {
        flagpos.sub(p->o);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDisable(GL_TEXTURE_2D);
        glPushMatrix();
        glColor4f(0.7f, 0.7f, 0.0f, ktfindicatoralpha / 100.0f);
        glTranslatef(VIRTW/2, VIRTH/2, 0);
        glRotatef(180.0f - p->yaw - flagpos.anglexy(), 0, 0, 1);
        glTranslatef(0, -200.0f, 0); // dist
        glBegin(GL_TRIANGLE_STRIP);
        glVertex3f(20.0f, 50.0f, 0.0f);
        glVertex3f(0.0f, 0.0f, 0.0f);
        glVertex3f(0.0f, 40.0f, 0.0f);
        glVertex3f(-20.0f, 50.0f, 0.0f);
        glEnd();
        glPopMatrix();
        glEnable(GL_TEXTURE_2D);
    }
}

extern int oldfashionedgunstats;

int getprevweaponsel(playerent *p) // get previous weapon or, if we don't know it, get the primary
{
    return p->prevweaponsel->type == GUN_ASSAULT && p->primweap->type != GUN_ASSAULT ? p->primweap->type : p->prevweaponsel->type;
}

void drawequipicons(playerent *p)
{
    glDisable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(1.0f, 1.0f, 1.0f, 0.2f+(sinf(lastmillis/100.0f)+1.0f)/2.0f);

    // health & armor
    if(p->armour) drawequipicon(HUDPOS_ARMOUR*2, 1650, (p->armour-1)/25, 2);
    else drawequipicon(HUDPOS_ARMOUR*2, 1650, 0, 2);
    drawequipicon(HUDPOS_HEALTH*2, 1650, 2, 3);
    if(p->mag[GUN_GRENADE]) drawequipicon(oldfashionedgunstats ? (HUDPOS_GRENADE + (((float)screenw / (float)screenh > 1.5f) ? 75 : 25)) * 2 : HUDPOS_GRENADE*2, 1650, 3, 1);

    // weapons
    int c = p->weaponsel->type != GUN_GRENADE ? p->weaponsel->type : getprevweaponsel(p), r = 0;
    if(c==GUN_AKIMBO) c = GUN_PISTOL; // same icon for akimb & pistol
    if(c>3) { c -= 4; r = 1; }

    if(p->weaponsel && valid_weapon(p->weaponsel->type)) drawequipicon(HUDPOS_WEAPON*2, 1650, c, r);
    glEnable(GL_BLEND);
}

void drawradarent(float x, float y, float yaw, int col, int row, float iconsize, bool pulse, const char *label = NULL, ...) PRINTFARGS(8, 9);

void drawradarent(float x, float y, float yaw, int col, int row, float iconsize, bool pulse, const char *label, ...)
{
    glPushMatrix();
    if(pulse) glColor4f(1.0f, 1.0f, 1.0f, 0.2f+(sinf(lastmillis/30.0f)+1.0f)/2.0f);
    else glColor4f(1, 1, 1, 1);
    glTranslatef(x, y, 0);
    glRotatef(yaw, 0, 0, 1);
    drawradaricon(-iconsize/2.0f, -iconsize/2.0f, iconsize, col, row);
    glPopMatrix();
    if(label && showmap)
    {
        glPushMatrix();
        glEnable(GL_BLEND);
        glTranslatef(iconsize/2, iconsize/2, 0);
        glScalef(1/2.0f, 1/2.0f, 1/2.0f);
        defvformatstring(lbl, label, label);
        draw_text(lbl, (int)(x*2), (int)(y*2));
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDisable(GL_BLEND);
        glPopMatrix();
    }
}

struct hudline : cline
{
    int type;

    hudline() : type(HUDMSG_INFO) {}
};

struct hudmessages : consolebuffer<hudline>
{
    hudmessages() : consolebuffer<hudline>(20) {}

    void addline(const char *sf)
    {
        if(conlines.length() && conlines[0].type&HUDMSG_OVERWRITE)
        {
            conlines[0].millis = totalmillis;
            conlines[0].type = HUDMSG_INFO;
            copystring(conlines[0].line, sf);
        }
        else consolebuffer<hudline>::addline(sf, totalmillis);
    }
    void editline(int type, const char *sf)
    {
        if(conlines.length() && ((conlines[0].type&HUDMSG_TYPE)==(type&HUDMSG_TYPE) || conlines[0].type&HUDMSG_OVERWRITE))
        {
            conlines[0].millis = totalmillis;
            conlines[0].type = type;
            copystring(conlines[0].line, sf);
        }
        else consolebuffer<hudline>::addline(sf, totalmillis).type = type;
    }
    void render()
    {
        if(!conlines.length()) return;
        glPushMatrix();
        glLoadIdentity();
        glOrtho(0, VIRTW*0.9f, VIRTH*0.9f, 0, -1, 1);
        int dispmillis = arenaintermission ? 6000 : 3000;
        loopi(min(conlines.length(), 3)) if(totalmillis-conlines[i].millis<dispmillis)
        {
            cline &c = conlines[i];
            int tw = text_width(c.line);
            draw_text(c.line, int(tw > VIRTW*0.9f ? 0 : (VIRTW*0.9f-tw)/2), int(((VIRTH*0.9f)/4*3)+FONTH*i+pow((totalmillis-c.millis)/(float)dispmillis, 4)*VIRTH*0.9f/4.0f));
        }
        glPopMatrix();
    }
};

hudmessages hudmsgs;

void hudoutf(const char *s, ...)
{
    defvformatstring(sf, s, s);
    hudmsgs.addline(sf);
    conoutf("%s", sf);
}

void hudonlyf(const char *s, ...)
{
    defvformatstring(sf, s, s);
    hudmsgs.addline(sf);
}

void hudeditf(int type, const char *s, ...)
{
    defvformatstring(sf, s, s);
    hudmsgs.editline(type, sf);
}

bool insideradar(const vec &centerpos, float radius, const vec &o)
{
    if(showmap) return !o.reject(centerpos, radius);
    return o.distxy(centerpos)<=radius;
}

bool isattacking(playerent *p) { return lastmillis-p->lastaction < 500; }

VARP(radarposition, 0, 0, 1);

vec getradarpos()
{
    float radarviewsize = min(VIRTW, VIRTH)/5;
    float halfviewsize = radarviewsize/2.0f;
    if(radarposition == 0)
    {
        return vec(radarviewsize + 88, radarviewsize + 80, 0);
    }
    float overlaysize = (VIRTH/6)*4.0f/3.25f;
    return vec(VIRTW-10-VIRTH/28-overlaysize, 10+VIRTH/52, 0);
}

VARP(showmapbackdrop, 0, 0, 2);
VARP(showmapbackdroptransparency, 0, 75, 100);
VARP(radarheight, 5, 150, 500);

void drawradar_showmap(playerent *p, int w, int h)
{
    float minimapviewsize = 3*min(VIRTW,VIRTH)/4; //minimap default size
    float halfviewsize = minimapviewsize/2.0f;
    float iconsize = radarentsize/0.2f;
    glColor3f(1.0f, 1.0f, 1.0f);
    glPushMatrix();
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    bool spect3rd = p->spectatemode > SM_FOLLOW1ST && p->spectatemode <= SM_FOLLOW3RD_TRANSPARENT;
    playerent *d = spect3rd ? players[p->followplayercn] : p;
    int p_baseteam = p->team == TEAM_SPECT && spect3rd ? team_base(players[p->followplayercn]->team) : team_base(p->team);
    extern GLuint minimaptex;
    vec centerpos(VIRTW/2 , VIRTH/2, 0.0f);
    if(showmapbackdrop)
    {
        glDisable(GL_TEXTURE_2D);
        if(showmapbackdrop==2) glBlendFunc(GL_ONE_MINUS_DST_ALPHA, GL_ONE_MINUS_SRC_COLOR);
        loopi(2)
        {
            int cg = i?(showmapbackdrop==2?((int)(255*(100-showmapbackdroptransparency)/100.0f)):0):(showmapbackdrop==2?((int)(255*(100-showmapbackdroptransparency)/100.0f)):64);
            int co = i?0:4;
            glColor3ub(cg, cg, cg);
            glBegin(GL_QUADS);
            glVertex2f( centerpos.x - halfviewsize - co, centerpos.y + halfviewsize + co);
            glVertex2f( centerpos.x + halfviewsize + co, centerpos.y + halfviewsize + co);
            glVertex2f( centerpos.x + halfviewsize + co, centerpos.y - halfviewsize - co);
            glVertex2f( centerpos.x - halfviewsize - co, centerpos.y - halfviewsize - co);
            glEnd();
        }
        glColor3ub(255,255,255);
        glEnable(GL_TEXTURE_2D);
    }
    glTranslatef(centerpos.x - halfviewsize, centerpos.y - halfviewsize , 0);
    static Texture *cached_showmap_radar = NULL;
    static string cached_showmap_name = "";
    if(strcmp(cached_showmap_name, getclientmap()))
    {
        copystring(cached_showmap_name, getclientmap());
        defformatstring(rp)("packages/maps/radar/%s.png", behindpath(getclientmap()));
        cached_showmap_radar = fileexists(findfile(rp, "rb"), "r") ? textureload(rp, 3) : NULL;
    }
    if(cached_showmap_radar)
    {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        quad(cached_showmap_radar->id, 0, 0, minimapviewsize, 0.0f, 0.0f, 1.0f);
    }
    else
    {
        glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_COLOR);
        quad(minimaptex, 0, 0, minimapviewsize, 0.0f, 0.0f, 1.0f);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDisable(GL_BLEND);
    }

    float gdim = max(clmapdims.xspan, clmapdims.yspan); //no border
    float offd = fabs((clmapdims.yspan - clmapdims.xspan) / 2.0f);
    if(!gdim) { gdim = ssize/2.0f; offd = 0; }
    float coordtrans = minimapviewsize / gdim;
    float offx = gdim == clmapdims.yspan ? offd : 0;
    float offy = gdim == clmapdims.xspan ? offd : 0;

    vec mdd = vec(clmapdims.x1 - offx, clmapdims.y1 - offy, 0);
    vec ppv = vec(p->o).sub(mdd).mul(coordtrans);

    if(!(p->isspectating() && spect3rd)) drawradarent(ppv.x, ppv.y, p->yaw, (p->state==CS_ALIVE || p->state==CS_EDITING) ? (isattacking(p) ? 2 : 0) : 1, 2, iconsize, isattacking(p), "%s", colorname(p)); // local player
    loopv(players) // other players
    {
        playerent *pl = players[i];
        if(!pl || pl == p || !team_isactive(pl->team)) continue;
        if(OUTBORD(pl->o.x, pl->o.y)) continue;
        int pl_baseteam = team_base(pl->team);
        if(p->team < TEAM_SPECT && ((m_teammode && !isteam(p_baseteam, pl_baseteam)) || (!m_teammode && !(spect3rd && d == pl)))) continue;
        if(p->team == TEAM_SPECT && !(spect3rd && (isteam(p_baseteam, pl_baseteam) || d == pl))) continue;
        vec rtmp = vec(pl->o).sub(mdd).mul(coordtrans);
        drawradarent(rtmp.x, rtmp.y, pl->yaw, pl->state==CS_ALIVE ? (isattacking(pl) ? 2 : 0) : 1, spect3rd && d == pl ? 2 : pl_baseteam, iconsize, isattacking(pl), "%s", colorname(pl));
    }
    if(m_flags_)
    {
        glColor4f(1.0f, 1.0f, 1.0f, (sinf(lastmillis / 100.0f) + 1.0f) / 2.0f);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        loopi(2) // flag items
        {
            flaginfo &f = flaginfos[i];
            entity *e = f.flagent;
            bool hasflagent = e && e->x != -1 && e->y != -1; // no base for flagentitydummies (HTF on maps without bases)
            if(hasflagent)
            {
                vec pos = vec(e->x, e->y, 0).sub(mdd).mul(coordtrans);
                drawradarent(pos.x, pos.y, 0, m_ktf ? 2 : f.team, 3, iconsize, false); // draw bases
            }
            if((f.state == CTFF_INBASE && hasflagent) || f.state == CTFF_DROPPED)
            {
                vec fltxoff = vec(8, -8, 0);
                vec cpos = vec(f.pos.x, f.pos.y, f.pos.z).sub(mdd).mul(coordtrans).add(fltxoff);
                float flgoff=fabs((radarentsize*2.1f)-8);
                drawradarent(cpos.x+flgoff, cpos.y-flgoff, 0, 3, m_ktf ? 2 : f.team, iconsize, false); // draw on entity pos or whereever dropped
            }
            if(f.state == CTFF_STOLEN)
            {
                if(m_teammode && !m_ktf && player1->team == TEAM_SPECT && (p->spectatemode == SM_DEATHCAM || p->spectatemode > SM_FOLLOW3RD_TRANSPARENT)) continue;
                float d2c = 1.6f * radarentsize/16.0f;
                vec apos(d2c, -d2c, 0);
                if(f.actor)
                {
                    apos.add(f.actor->o);
                    bool tm = i != p_baseteam;
                    if(m_htf) tm = !tm;
                    else if(m_ktf) tm = true;
                    if(tm)
                    {
                        apos.sub(mdd).mul(coordtrans);
                        drawradarent(apos.x, apos.y, 0, 3, m_ktf ? 2 : f.team, iconsize, true); // draw near flag thief
                    }
                }
            }
        }
    }
    if(m_bomb)
    {
        glColor4f(1.0f, 1.0f, 1.0f, (sinf(lastmillis / 100.0f) + 1.0f) / 2.0f);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        loopi(2)
        {
            if(bombinfo.sites[i].x >= 0 && !OUTBORD(bombinfo.sites[i].x, bombinfo.sites[i].y))
            {
                vec pos = vec(bombinfo.sites[i].x, bombinfo.sites[i].y, 0).sub(mdd).mul(coordtrans);
                bool is_planted_here = (bombinfo.state == BOMB_PLANTED || bombinfo.state == BOMB_DEFUSING) && (bombinfo.site == i);
                drawradarent(pos.x, pos.y, 0, is_planted_here ? 2 : 3, is_planted_here ? 3 : 2, iconsize, true, i == 0 ? "Site A" : "Site B"); // bomb site
            }
        }
        if(bombinfo.pos.x >= 0 && !OUTBORD(bombinfo.pos.x, bombinfo.pos.y)
           && (bombinfo.state == BOMB_PLANTED || bombinfo.state == BOMB_DEFUSING
               || (bombinfo.state == BOMB_LIVE && bombinfo.carrier < 0 && bombinfo.dropped)))
        {
            vec pos = vec(bombinfo.pos).sub(mdd).mul(coordtrans);
            drawradarent(pos.x, pos.y, 0, 2, 3, iconsize, true); // bomb
        }
    }
    glEnable(GL_BLEND);
    glPopMatrix();
}

void drawradar_vicinity(playerent *p, int w, int h)
{
    bool spect3rd = p->spectatemode > SM_FOLLOW1ST && p->spectatemode <= SM_FOLLOW3RD_TRANSPARENT;
    playerent *d = spect3rd ? players[p->followplayercn] : p;
    int p_baseteam = p->team == TEAM_SPECT && spect3rd ? team_base(players[p->followplayercn]->team) : team_base(p->team);
    extern GLuint minimaptex;
    int gdim = max(clmapdims.xspan, clmapdims.yspan);
    float radarviewsize = min(VIRTW,VIRTH)/5;
    float halfviewsize = radarviewsize/2.0f;
    float iconsize = radarentsize/0.4f;
    float scaleh = radarheight/(2.0f*gdim);
    float scaled = radarviewsize/float(radarheight);
    float offd = fabs((clmapdims.yspan - clmapdims.xspan) / 2.0f);
    if(gdim < 1) { gdim = ssize/2; offd = 0; }
    float offx = gdim == clmapdims.yspan ? offd : 0;
    float offy = gdim == clmapdims.xspan ? offd : 0;
    vec rtr = vec(clmapdims.x1 - offx, clmapdims.y1 - offy, 0);
    vec rsd = vec(clmapdims.xm, clmapdims.ym, 0);
    float d2s = radarheight * radarheight / 4.0f;
    glColor3f(1.0f, 1.0f, 1.0f);
    glPushMatrix();
    vec centerpos(radarposition == 0 ? (halfviewsize+72) : (VIRTW-halfviewsize-72), halfviewsize+64, 0);
    glTranslatef(centerpos.x, centerpos.y, 0);
    glRotatef(-camera1->yaw, 0, 0, 1);
    glTranslatef(-halfviewsize, -halfviewsize, 0);
    vec d4rc = vec(d->o).sub(rsd).normalize().mul(0);
    vec usecenter = vec(d->o).sub(rtr).sub(d4rc);

    static Texture *cached_vicinity_radar = NULL;
    static string cached_vicinity_name = "";
    if(strcmp(cached_vicinity_name, getclientmap()))
    {
        copystring(cached_vicinity_name, getclientmap());
        defformatstring(rp)("packages/maps/radar/%s.png", behindpath(getclientmap()));
        cached_vicinity_radar = fileexists(findfile(rp, "rb"), "r") ? textureload(rp, 3) : NULL;
    }

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0.06f, 0.09f, 0.13f, 0.85f);
    static Texture *solid_disc_tex = NULL;
    if(!solid_disc_tex) solid_disc_tex = textureload("packages/misc/compass-base.png", 3);
    if(solid_disc_tex)
    {
        circle(solid_disc_tex->id, halfviewsize, halfviewsize, halfviewsize, 0.5f, 0.5f, 0.5f, 31);
    }

    if(cached_vicinity_radar)
    {
        glColor4f(1.0f, 1.0f, 1.0f, 0.95f);
        circle(cached_vicinity_radar->id, halfviewsize, halfviewsize, halfviewsize, usecenter.x/(float)gdim, usecenter.y/(float)gdim, scaleh, 31);
    }
    else
    {
        glDisable(GL_BLEND);
        circle(minimaptex, halfviewsize, halfviewsize, halfviewsize, usecenter.x/(float)gdim, usecenter.y/(float)gdim, scaleh, 31);
        glEnable(GL_BLEND);
    }
    glTranslatef(halfviewsize, halfviewsize, 0);

    if(!(p->isspectating() && spect3rd)) drawradarent(0, 0, p->yaw, (p->state==CS_ALIVE || p->state==CS_EDITING) ? (isattacking(p) ? 2 : 0) : 1, 2, iconsize, isattacking(p), "%s", colorname(p)); // local player
    loopv(players) // other players
    {
        playerent *pl = players[i];
        if(!pl || pl == p || !team_isactive(pl->team)) continue;
        if(OUTBORD(pl->o.x, pl->o.y)) continue;
        int pl_baseteam = team_base(pl->team);
        if(p->team < TEAM_SPECT && ((m_teammode && !isteam(p_baseteam, pl_baseteam)) || (!m_teammode && !(spect3rd && d == pl)))) continue;
        if(p->team == TEAM_SPECT && !(spect3rd && (isteam(p_baseteam, pl_baseteam) || d == pl))) continue;
        vec rtmp = vec(pl->o).sub(d->o);
        float dist = sqrtf(rtmp.x*rtmp.x + rtmp.y*rtmp.y);
        float maxdist = radarheight / 2.0f;
        if(dist > maxdist && maxdist > 0)
        {
            rtmp.mul(maxdist * 0.92f / dist); // Clamp teammate to radar border so they remain visible across entire map
        }
        rtmp.mul(scaled);
        drawradarent(rtmp.x, rtmp.y, pl->yaw, pl->state==CS_ALIVE ? (isattacking(pl) ? 2 : 0) : 1, spect3rd && d == pl ? 2 : pl_baseteam, iconsize, isattacking(pl), "%s", colorname(pl));
        if(m_bomb && bombinfo.carrier == pl->clientnum)
        {
            drawradarent(rtmp.x + iconsize*0.4f, rtmp.y - iconsize*0.4f, 0, 2, 3, iconsize*0.75f, true);
        }
    }
    if(m_flags_)
    {
        glColor4f(1.0f, 1.0f, 1.0f, (sinf(lastmillis / 100.0f) + 1.0f) / 2.0f);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        float d2c = 1.6f * radarentsize/16.0f;
        loopi(2) // flag items
        {
            flaginfo &f = flaginfos[i];
            entity *e = f.flagent;
            bool hasflagent = e && e->x != -1 && e->y != -1; // no base for flagentitydummies (HTF on maps without bases)
            if(hasflagent)
            {
                vec pos = vec(e->x, e->y, 0).sub(d->o);
                if(pos.sqrxy() < d2s)
                {
                    pos.mul(scaled);
                    drawradarent(pos.x, pos.y, 0, m_ktf ? 2 : f.team, 3, iconsize, false); // draw bases [circle doesn't need rotating]
                }
            }
            if((f.state == CTFF_INBASE && hasflagent) || f.state == CTFF_DROPPED)
            {
                vec cpos = vec(f.pos.x, f.pos.y, f.pos.z).sub(d->o);
                if(cpos.sqrxy() < d2s)
                {
                    cpos.mul(scaled);
                    float flgoff=radarentsize/0.68f;
                    float ryaw=(camera1->yaw-45)*RAD;
                    float offx=flgoff*cosf(-ryaw);
                    float offy=flgoff*sinf(-ryaw);
                    drawradarent(cpos.x+offx, cpos.y-offy, camera1->yaw, 3, m_ktf ? 2 : f.team, iconsize, false); // draw flag on entity pos or whereever dropped
                }
            }
            if(f.state == CTFF_STOLEN)
            {
                if(m_teammode && !m_ktf && player1->team == TEAM_SPECT && (p->spectatemode == SM_DEATHCAM || p->spectatemode > SM_FOLLOW3RD_TRANSPARENT)) continue;
                vec apos(d2c, -d2c, 0);
                if(f.actor)
                {
                    apos.add(f.actor->o);
                    bool tm = i != p_baseteam;
                    if(m_htf) tm = !tm;
                    else if(m_ktf) tm = true;
                    if(tm)
                    {
                        apos.sub(d->o);
                        if(apos.sqrxy() < d2s)
                        {
                            apos.mul(scaled);
                            drawradarent(apos.x, apos.y, camera1->yaw, 3, m_ktf ? 2 : f.team, iconsize, true); // draw near flag thief
                        }
                    }
                }
            }
        }
    }
    if(m_bomb)
    {
        glColor4f(1.0f, 1.0f, 1.0f, (sinf(lastmillis / 100.0f) + 1.0f) / 2.0f);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        loopi(2)
        {
            if(bombinfo.sites[i].x >= 0)
            {
                vec pos = vec(bombinfo.sites[i].x, bombinfo.sites[i].y, 0).sub(d->o);
                pos.z = 0;
                float dist = pos.magnitude();
                float maxdist = radarheight / 2.0f;
                if(dist > maxdist && maxdist > 0)
                {
                    pos.mul(maxdist * 0.90f / dist);
                }
                pos.mul(scaled);

                bool is_planted_here = (bombinfo.state == BOMB_PLANTED || bombinfo.state == BOMB_DEFUSING) && (bombinfo.site == i);
                drawradarent(pos.x, pos.y, 0, is_planted_here ? 2 : 3, is_planted_here ? 3 : 2, iconsize, true); // bomb site

                glPushMatrix();
                glEnable(GL_BLEND);
                glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
                glTranslatef(pos.x + iconsize * 0.4f, pos.y - iconsize * 0.5f, 0);
                glScalef(0.6f, 0.6f, 1.0f);
                if(is_planted_here)
                {
                    int flash = (lastmillis / 150) % 2;
                    draw_text(i == 0 ? "A" : "B", 0, 0, 0xFF, flash ? 0x20 : 0xFF, flash ? 0x20 : 0x20);
                }
                else
                {
                    draw_text(i == 0 ? "A" : "B", 0, 0, 0x55, 0xFF, 0x55);
                }
                glDisable(GL_BLEND);
                glPopMatrix();
            }
        }
        if(bombinfo.pos.x >= 0 && (bombinfo.state == BOMB_PLANTED || bombinfo.state == BOMB_DEFUSING
            || (bombinfo.state == BOMB_LIVE && bombinfo.carrier < 0 && bombinfo.dropped)))
        {
            vec pos = vec(bombinfo.pos).sub(d->o);
            pos.z = 0;
            float dist = pos.magnitude();
            float maxdist = radarheight / 2.0f;
            if(dist > maxdist && maxdist > 0)
            {
                pos.mul(maxdist * 0.90f / dist);
            }
            pos.mul(scaled);
            drawradarent(pos.x, pos.y, 0, 2, 3, iconsize, true); // bomb
        }
    }
    glEnable(GL_BLEND);
    glPopMatrix();
    // eye candy:
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor3f(1, 1, 1);
    static Texture *bordertex = NULL;
    if(!bordertex) bordertex = textureload("packages/misc/compass-base.png", 3);
    quad(bordertex->id, centerpos.x-halfviewsize-16, centerpos.y-halfviewsize-16, radarviewsize+32, 0, 0, 1, 1);
    if(!hidecompass)
    {
        static Texture *compasstex = NULL;
        if(!compasstex) compasstex = textureload("packages/misc/compass-rose.png", 3);
        glPushMatrix();
        glTranslatef(centerpos.x, centerpos.y, 0);
        glRotatef(-camera1->yaw, 0, 0, 1);
        quad(compasstex->id, -halfviewsize-8, -halfviewsize-8, radarviewsize+16, 0, 0, 1, 1);
        glPopMatrix();
    }
}

void drawradar(playerent *p, int w, int h)
{
    if(showmap) drawradar_showmap(p,w,h);
    else drawradar_vicinity(p,w,h);
}

void drawteamicons(int w, int h, bool spect)
{
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor3f(1, 1, 1);
    static Texture *icons = NULL;
    if(!icons) icons = textureload("packages/misc/teamicons.png", 3);
    float s = 60.0f;
    if(player1->team < TEAM_SPECT || spect) quad(icons->id, VIRTW - s - 20, 15, s, team_base(spect ? players[player1->followplayercn]->team : player1->team) ? 0.5f : 0, 0, 0.49f, 1.0f);
}

int damageblendmillis = 0;
void *damageblendplayer = NULL;

VARFP(damagescreen, 0, 1, 1, { if(!damagescreen) damageblendmillis = 0; });
VARP(damagescreenfactor, 1, 7, 100);
VARP(damagescreenalpha, 1, 45, 100);
VARP(damagescreenfade, 0, 125, 1000);

void damageblend(int n, void *p)
{
    if(!damagescreen) return;
    if(lastmillis > damageblendmillis || damageblendplayer != p) damageblendmillis = lastmillis;
    damageblendmillis = min(damageblendmillis + n * damagescreenfactor, lastmillis + 3999);
    damageblendplayer = p;
}

inline char rangecolor(int val, const char *colors, int thres1, int thres2, int thres3)
{
    if(val < thres1) return colors[0];
    else if(val < thres2) return colors[1];
    else if(val < thres3) return colors[2];
    return colors[3];
}

string enginestateinfo = "";
COMMANDF(getEngineState, "", () { result(enginestateinfo); });

VARP(gametimedisplay,0,1,2);
VARP(dbgpos,0,0,1);
VARP(showtargetname,0,1,1);
VARP(showspeed, 0, 0, 1);
VAR(blankouthud, 0, 0, 10000); //for "clean" screenshot
VARP(overviewflags, 0, 1, 2); // SM_OVERVIEW flag rendering: 0:regular, 1:model-askew 2:radarents
string gtime;
int dimeditinfopanel = 255;


const char *ghoststrings[] =
{
  "none", "deathcam", "chase 1st", "chase 3rd [O]", "chase 3rd [A]", "fly", "overview", ""
};

// ---------------------------------------------------------------------------
// mode & objective HUD
//
// Small two-line panel at the top of the screen: the game mode in plain
// English and what the local player is supposed to do right now. Labels are
// kept to one or two words so they stay readable in the bitmap font.
// ---------------------------------------------------------------------------

VARP(hidemodeinfo, 0, 0, 1);
VARP(hudmodetest, 0, 0, 1);

static const char *hudmodename(int mode)
{
    switch(mode)
    {
        case GMODE_TEAMDEATHMATCH:
        case GMODE_BOTTEAMDEATHMATCH:    return "TEAM DEATHMATCH";
        case GMODE_DEATHMATCH:
        case GMODE_BOTDEATHMATCH:        return "DEATHMATCH";
        case GMODE_CTF:                  return "CAPTURE FLAG";
        case GMODE_KEEPTHEFLAG:
        case GMODE_TEAMKEEPTHEFLAG:      return "KEEP FLAG";
        case GMODE_KEEPTHEFLAGCONTINUE:  return "KEEP FLAG+";
        case GMODE_HUNTTHEFLAG:          return "HUNT FLAG";
        case GMODE_LASTSWISSSTANDING:
        case GMODE_TEAMLSS:
        case GMODE_BOTLSS:               return "KNIFE ONLY";
        case GMODE_ONESHOTONEKILL:
        case GMODE_TEAMONESHOTONEKILL:
        case GMODE_BOTONESHOTONEKILL:
        case GMODE_BOTTEAMONESHOTONKILL: return "ONE SHOT";
        case GMODE_PISTOLFRENZY:
        case GMODE_TEAMPF:
        case GMODE_BOTPISTOLFRENZY:      return "PISTOL ONLY";
        case GMODE_SURVIVOR:
        case GMODE_TEAMSURVIVOR:
        case GMODE_BOTTEAMSURVIVOR:      return "SURVIVOR";
        case GMODE_BOMB:                 return "BOMB DEFUSAL";
        case GMODE_COOPEDIT:             return "COOP EDIT";
        default:                         return acronymmodestr(mode);
    }
}

static const char *hudmodeobjective()
{
    if(m_bomb)
    {
        bool attacker = team_isactive(player1->team) && team_base(player1->team) == bombinfo.attackerteam;
        switch(bombinfo.state)
        {
            case BOMB_PLANTING: return attacker ? "PLANTING" : "STOP THE PLANT";
            case BOMB_PLANTED:  return attacker ? "PROTECT BOMB" : "DEFUSE BOMB";
            case BOMB_DEFUSING: return attacker ? "PROTECT BOMB" : "DEFUSING";
            case BOMB_END:      return "ROUND OVER";
            default:            return attacker ? "PLANT BOMB" : "DEFEND SITES";
        }
    }
    if(m_ctf)    return "STEAL FLAG";
    if(m_htf)    return "HUNT FLAG";
    if(m_ktf)    return "HOLD FLAG";
    if(m_lss)    return "LAST ALIVE";
    if(m_osok)   return "ONE SHOT";
    if(m_pistol) return "PISTOL ONLY";
    if(m_lms)    return "LAST ALIVE";
    if(m_coop)   return "BUILD MAP";
    return "MOST KILLS";
}

void drawmodeinfo()
{
    if(hidemodeinfo || (!hudmodetest && !multiplayer(NULL) && !m_botmode)) return;

    const char *name = hudmodename(gamemode);
    const char *obj = hudmodeobjective();
    int namew = text_width(name), objw = text_width(obj);
    int x1 = (VIRTW * 2 - namew) / 2, x2 = (VIRTW * 2 - objw) / 2;
    int y1 = FONTH * 3 / 2, y2 = y1 + FONTH + 2;

    // darken the strip behind the labels so they stay readable on bright maps
    int bx1 = min(x1, x2) - FONTH, bx2 = max(x1 + namew, x2 + objw) + FONTH;
    int by1 = y1 - FONTH / 2, by2 = y2 + FONTH + FONTH / 4;
    glDisable(GL_TEXTURE_2D);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0, 0, 0, 0.45f);
    glBegin(GL_TRIANGLE_STRIP);
    glVertex2f(bx1, by1); glVertex2f(bx2, by1); glVertex2f(bx1, by2); glVertex2f(bx2, by2);
    glEnd();
    glEnable(GL_TEXTURE_2D);

    // drop shadow first, then the text itself
    draw_text(name, x1 + 2, y1 + 2, 0, 0, 0, 190);
    draw_text(obj,  x2 + 2, y2 + 2, 0, 0, 0, 190);
    draw_text(name, x1, y1, 255, 255, 255, 235);
    draw_text(obj,  x2, y2, 210, 230, 180, 235);
}

struct killfeed_item
{
    string killer;
    string victim;
    int kteam;
    int vteam;
    int gun;
    bool headshot;
    bool backstab;
    int millis;
};

#define MAX_KILLFEED 6
static vector<killfeed_item> killfeed_items;

void addkillfeed(const char *killer, int kteam, const char *victim, int vteam, int gun, bool headshot, bool backstab)
{
    killfeed_item k;
    copystring(k.killer, killer ? killer : "");
    k.kteam = kteam;
    copystring(k.victim, victim ? victim : "");
    k.vteam = vteam;
    k.gun = gun;
    k.headshot = headshot;
    k.backstab = backstab;
    k.millis = totalmillis;
    killfeed_items.add(k);
    if(killfeed_items.length() > MAX_KILLFEED) killfeed_items.remove(0);
}

void drawkillfeed()
{
    if(killfeed_items.empty()) return;
    static Texture *itemstex = NULL;
    if(!itemstex) itemstex = textureload("packages/misc/items.png", 3);

    int start_y = 155; // positioned cleanly below the top-right timer and team badge
    int right_margin = VIRTW * 2 - 40;
    int row_h = 70;

    loopvrev(killfeed_items)
    {
        if(totalmillis - killfeed_items[i].millis > 7000)
            killfeed_items.remove(i);
    }

    loopv(killfeed_items)
    {
        killfeed_item &k = killfeed_items[i];
        int age = totalmillis - k.millis;
        if(age > 7000) continue;

        float alpha = 1.0f;
        if(age > 6000) alpha = 1.0f - (age - 6000) / 1000.0f;
        int a_ub = clamp((int)(alpha * 255), 0, 255);

        // CLA (Terrorists) = Red (\f3), RVSF (CT) = Blue (\f1)
        const char *kcol = (k.kteam == TEAM_CLA) ? "\f3" : ((k.kteam == TEAM_RVSF) ? "\f1" : "\f0");
        const char *vcol = (k.vteam == TEAM_CLA) ? "\f3" : ((k.vteam == TEAM_RVSF) ? "\f1" : "\f0");

        defformatstring(kstr)("%s%s", kcol, k.killer[0] ? k.killer : "world");
        defformatstring(vstr)("%s%s", vcol, k.victim);

        int kw = text_width(kstr);
        int vw = text_width(vstr);
        int iconsize = 65;

        const char *special_str = "";
        if(k.headshot) special_str = " \f3[HS]";
        else if(k.backstab) special_str = " \f3[STAB]";
        int sw = text_width(special_str);

        int total_w = kw + 15 + iconsize + 15 + sw + 10 + vw;
        int box_x = right_margin - total_w - 20;
        int box_y = start_y + i * (row_h + 10);
        int box_w = total_w + 30;
        int box_h = row_h;

        // Draw translucent dark background box behind killfeed notice
        glDisable(GL_TEXTURE_2D);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glColor4ub(15, 15, 18, (uchar)(alpha * 190));

        glBegin(GL_TRIANGLE_STRIP);
        glVertex2f(box_x, box_y);
        glVertex2f(box_x + box_w, box_y);
        glVertex2f(box_x, box_y + box_h);
        glVertex2f(box_x + box_w, box_y + box_h);
        glEnd();

        // Border outline
        glColor4ub(80, 80, 85, (uchar)(alpha * 120));
        glBegin(GL_LINE_LOOP);
        glVertex2f(box_x, box_y);
        glVertex2f(box_x + box_w, box_y);
        glVertex2f(box_x + box_w, box_y + box_h);
        glVertex2f(box_x, box_y + box_h);
        glEnd();

        glEnable(GL_TEXTURE_2D);

        // Draw killer name
        int cur_x = box_x + 15;
        int text_y = box_y + (box_h - FONTH) / 2;
        draw_text(kstr, cur_x, text_y, 255, 255, 255, a_ub);
        cur_x += kw + 15;

        // Draw weapon graphic icon from items.png
        if(itemstex && valid_weapon(k.gun))
        {
            int c = k.gun != GUN_GRENADE ? k.gun : 3, r = 0;
            if(c == GUN_AKIMBO) c = GUN_PISTOL;
            if(c > 3) { c -= 4; r = 1; }
            if(k.gun == GUN_GRENADE) { c = 3; r = 1; }

            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            glColor4ub(255, 255, 255, a_ub);
            float icon_y = box_y + (box_h - iconsize) / 2.0f;
            drawicon(itemstex, cur_x, icon_y, iconsize, c, r, 0.25f);
        }
        else
        {
            const char *wname = valid_weapon(k.gun) ? guns[k.gun].title : "x";
            draw_text(wname, cur_x, text_y, 200, 200, 200, a_ub);
        }
        cur_x += iconsize + 10;

        // Draw special (Headshot / Backstab)
        if(special_str[0])
        {
            draw_text(special_str, cur_x, text_y, 255, 255, 255, a_ub);
            cur_x += sw + 10;
        }

        // Draw victim name
        draw_text(vstr, cur_x, text_y, 255, 255, 255, a_ub);
    }
}

void draw_round_end_banner(int center_x, int base_y)
{
    if(bombinfo.state != BOMB_END) return;
    bool t_win = (bombinfo.result == BOMB_RESULT_ATTACKERS);
    const char *win_title = t_win ? "TERRORISTS WIN THE ROUND" : "COUNTER-TERRORISTS WIN THE ROUND";
    const char *win_reason = "";
    switch(bombinfo.reason)
    {
        case BOMB_REASON_EXPLODED:   win_reason = "Target Destroyed (C4 Exploded)"; break;
        case BOMB_REASON_DEFUSED:    win_reason = "Bomb Defused"; break;
        case BOMB_REASON_TIME:       win_reason = "Target Protected (Time Expired)"; break;
        case BOMB_REASON_ELIMINATED: win_reason = t_win ? "All Counter-Terrorists Eliminated" : "All Terrorists Eliminated"; break;
        default: break;
    }

    int box_w = 1200;
    int box_h = 160;
    int box_x = center_x - box_w / 2;
    int box_y = base_y;

    glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // Dark translucent background card
    if(t_win) glColor4ub(35, 8, 8, 225); // Dark Crimson for Terrorists
    else      glColor4ub(8, 20, 38, 225); // Dark Navy Blue for CT

    glBegin(GL_TRIANGLE_STRIP);
    glVertex2f(box_x, box_y);
    glVertex2f(box_x + box_w, box_y);
    glVertex2f(box_x, box_y + box_h);
    glVertex2f(box_x + box_w, box_y + box_h);
    glEnd();

    // Bold accent stripe on top and bottom
    if(t_win) glColor4ub(230, 40, 40, 255);
    else      glColor4ub(50, 140, 245, 255);

    glBegin(GL_TRIANGLE_STRIP);
    glVertex2f(box_x, box_y);
    glVertex2f(box_x + box_w, box_y);
    glVertex2f(box_x, box_y + 6);
    glVertex2f(box_x + box_w, box_y + 6);
    glEnd();

    glBegin(GL_TRIANGLE_STRIP);
    glVertex2f(box_x, box_y + box_h - 6);
    glVertex2f(box_x + box_w, box_y + box_h - 6);
    glVertex2f(box_x, box_y + box_h);
    glVertex2f(box_x + box_w, box_y + box_h);
    glEnd();

    glColor4ub(90, 90, 95, 140);
    glBegin(GL_LINE_LOOP);
    glVertex2f(box_x, box_y);
    glVertex2f(box_x + box_w, box_y);
    glVertex2f(box_x + box_w, box_y + box_h);
    glVertex2f(box_x, box_y + box_h);
    glEnd();

    glEnable(GL_TEXTURE_2D);

    defformatstring(title_str)("%s%s", t_win ? "\f3" : "\f1", win_title);
    int tw = text_width(title_str);
    draw_text(title_str, center_x - tw / 2, box_y + 32, 255, 255, 255);

    if(win_reason[0])
    {
        defformatstring(reason_str)("\f2%s", win_reason);
        int rw = text_width(reason_str);
        draw_text(reason_str, center_x - rw / 2, box_y + 95, 255, 255, 255);
    }
}

void draw_mvp_banner(int center_x, int base_y)
{
    if(current_mvp.displayuntil <= lastmillis || !current_mvp.name[0]) return;

    int box_w = 1000;
    int box_h = 95;
    int box_x = center_x - box_w / 2;
    int box_y = base_y;

    glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // Dark gold/black card background
    glColor4ub(22, 18, 10, 230);
    glBegin(GL_TRIANGLE_STRIP);
    glVertex2f(box_x, box_y);
    glVertex2f(box_x + box_w, box_y);
    glVertex2f(box_x, box_y + box_h);
    glVertex2f(box_x + box_w, box_y + box_h);
    glEnd();

    // Gold borders
    glColor4ub(240, 195, 30, 255);
    glBegin(GL_TRIANGLE_STRIP);
    glVertex2f(box_x, box_y);
    glVertex2f(box_x + box_w, box_y);
    glVertex2f(box_x, box_y + 4);
    glVertex2f(box_x + box_w, box_y + 4);
    glEnd();

    glBegin(GL_LINE_LOOP);
    glVertex2f(box_x, box_y);
    glVertex2f(box_x + box_w, box_y);
    glVertex2f(box_x + box_w, box_y + box_h);
    glVertex2f(box_x, box_y + box_h);
    glEnd();

    glEnable(GL_TEXTURE_2D);

    defformatstring(mvpline)("\f0★ ROUND MVP: \f1%s \f0(%s) ★", current_mvp.name, current_mvp.reason);
    int mw = text_width(mvpline);
    draw_text(mvpline, center_x - mw / 2, box_y + (box_h - FONTH) / 2, 255, 215, 0);
}

void gl_drawhud(int w, int h, int curfps, int nquads, int curvert, bool underwater, int elapsed)
{
    if(blankouthud > 0) { blankouthud -= elapsed; return; }
    else blankouthud = 0;
    playerent *p = camera1->type<ENT_CAMERA ? (playerent *)camera1 : player1;
    bool spectating = player1->isspectating();
    bool is_spect = (player1->spectatemode >= SM_FOLLOW1ST && player1->spectatemode <= SM_FOLLOW3RD_TRANSPARENT &&
        players.inrange(player1->followplayercn) && players[player1->followplayercn]);

    glDisable(GL_DEPTH_TEST);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, VIRTW, VIRTH, 0, -1, 1);
    glEnable(GL_BLEND);

    if(bombhudmarker)
    { // bomb defusal: icon above the player carrying the bomb
        static Texture *bombtex = NULL;
        if(!bombtex) bombtex = textureload("packages/misc/items.png", 3);
        if(bombtex)
        {
            float s = VIRTH/12.0f;
            float x = bombhudx * VIRTW / w - s/2, y = bombhudy * VIRTH / h - s/2;
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            glEnable(GL_TEXTURE_2D);
            glColor3f(1.0f, 1.0f, 1.0f);
            drawicon(bombtex, x, y, s, 3, 1, 1/4.0f); // grenade icon from items.png
        }
    }


    if(underwater)
    {
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glColor4ub(hdr.watercolor[0], hdr.watercolor[1], hdr.watercolor[2], 102);

        glBegin(GL_TRIANGLE_STRIP);
        glVertex2f(0, 0);
        glVertex2f(VIRTW, 0);
        glVertex2f(0, VIRTH);
        glVertex2f(VIRTW, VIRTH);
        glEnd();
    }

    if(lastmillis < damageblendmillis && damageblendplayer == p)
    {
        static Texture *damagetex = NULL;
        if(!damagetex) damagetex = textureload("packages/misc/damage.png", 3);

        glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, damagetex->id);
        float fade = damagescreenalpha/100.0f;
        if(damageblendmillis - lastmillis < damagescreenfade)
            fade *= float(damageblendmillis - lastmillis)/damagescreenfade;
        glColor4f(fade, fade, fade, fade);

        glBegin(GL_TRIANGLE_STRIP);
        glTexCoord2f(0, 0); glVertex2f(0, 0);
        glTexCoord2f(1, 0); glVertex2f(VIRTW, 0);
        glTexCoord2f(0, 1); glVertex2f(0, VIRTH);
        glTexCoord2f(1, 1); glVertex2f(VIRTW, VIRTH);
        glEnd();
    }

    glEnable(GL_TEXTURE_2D);

    playerent *targetplayer = playerincrosshair();
    bool menu = menuvisible();
    bool command = getcurcommand(NULL) ? true : false;
    bool reloading = lastmillis < p->weaponsel->reloading + p->weaponsel->info.reloadtime;
    if(p->state==CS_ALIVE || p->state==CS_EDITING)
    {
        bool drawteamwarning = crosshairteamsign && targetplayer && isteam(targetplayer->team, p->team) && targetplayer->state==CS_ALIVE;
        p->weaponsel->renderaimhelp(drawteamwarning);
        if(!editmode && !showmap) drawktfindicator(p);
    }

    // glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); // without below condition it was always set in drawdmgindicator()
    if(damageindicatorplayer == p || (is_spect && getclient(player1->followplayercn) == damageindicatorplayer)) drawdmgindicator(p);

    if(p->state==CS_ALIVE) drawequipicons(p);

    if(!editmode)
    {
        if(player1->spectatemode <= SM_FLY) drawradar(p, w, h); // Always draw radar during gameplay (spectatemode <= SM_FLY)
        glMatrixMode(GL_MODELVIEW);
        if(!hideteam && m_teammode) drawteamicons(w, h, is_spect);
        glMatrixMode(GL_PROJECTION);
    }

    char *infostr = editinfo();
    int commandh = HUDPOS_Y_BOTTOMLEFT + FONTH;
    if(command) commandh -= rendercommand(-1, HUDPOS_Y_BOTTOMLEFT, VIRTW - FONTH); // dryrun to get height
    else if(infostr)
    {
        glPushMatrix();
        glLoadIdentity();
        glOrtho(0, VIRTW * 2, VIRTH * 2, 0, -1, 1);
        glScalef(1.0, 1.0, 1.0); //set scale
        draw_text(infostr, 48, VIRTH * 2 - 3 * FONTH);
        glPopMatrix();
    }
    else if(targetplayer && showtargetname) 
    {
        defformatstring(tpinfo)("%s [cn:%d]", colorname(targetplayer), targetplayer->clientnum);
        draw_text(tpinfo, HUDPOS_X_BOTTOMLEFT, HUDPOS_Y_BOTTOMLEFT);
    }
    glLoadIdentity();
    glOrtho(0, VIRTW*2, VIRTH*2, 0, -1, 1);
    if(targetplayer && isteam(targetplayer->team, p->team) && targetplayer->state == CS_ALIVE)
    {
        // Display teammate name centered directly beneath the prohibition crosshair
        defformatstring(mate_str)("%s", colorname(targetplayer));
        int mw = text_width(mate_str);
        int mx = VIRTW - mw / 2;
        int my = VIRTH + 52;
        draw_text(mate_str, mx + 2, my + 2, 0, 0, 0, 220);
        draw_text(mate_str, mx, my, 255, 255, 255, 255);
    }
    drawmodeinfo();
    drawkillfeed();
    extern void r_accuracy(int h);
    extern void *scoremenu;
    extern gmenu *curmenu;
    if(!is_spect && !editmode && !watchingdemo && !command && curmenu == scoremenu) r_accuracy(commandh);
    if(!hideconsole) renderconsole();
    formatstring(enginestateinfo)("%d %d %d %d %d", curfps, lod_factor(), nquads, curvert, xtraverts);

    string ltime, text;
    const char *ltimeformat = getalias("wallclockformat");
    bool wallclock = ltimeformat && *ltimeformat;
    //wallclockformat beginning with "U" shows UTC/GMT time
    if(wallclock) filtertext(ltime, timestring(*ltimeformat != 'U', ltimeformat + int(*ltimeformat == 'U')), FTXT_TOLOWER);

    if(showstats)
    {
        if(showstats==2 && !dbgpos)
        {
            int left = (VIRTW-225-10)*2, top = (VIRTH*7/8)*2, ttll = VIRTW*2 - 3*FONTH/2, lf = lod_factor();
            blendbox(left - 24, top - 24, VIRTW*2 - 72, VIRTH*2 - 48, true, -1);

            draw_text("fps", left - (text_width("fps") + FONTH/2), top);
            draw_text("lod", left - (text_width("lod") + FONTH/2), top + 80);
            draw_text("wqd", left - (text_width("wqd") + FONTH/2), top + 160);
            draw_text("wvt", left - (text_width("wvt") + FONTH/2), top + 240);
            draw_text("evt", left - (text_width("evt") + FONTH/2), top + 320);

            formatstring(text)("\f%c%d", rangecolor(curfps, "xwvu", 30, 100, 150), curfps);             draw_text(text, ttll - text_width(text), top);
            formatstring(text)("\f%c%d", rangecolor(lf, "uvwx", 199, 299, 399), lf);                    draw_text(text, ttll - text_width(text), top + 80);
            formatstring(text)("\f%c%d", rangecolor(nquads, "uvwx", 3999, 5999, 7999), nquads);         draw_text(text, ttll - text_width(text), top + 160);
            formatstring(text)("\f%c%d", rangecolor(curvert, "uvwx", 3999, 5999, 7999), curvert);       draw_text(text, ttll - text_width(text), top + 240);
            formatstring(text)("\f%c%d", rangecolor(xtraverts, "uvwx", 3999, 5999, 7999), xtraverts);   draw_text(text, ttll - text_width(text), top + 320);

            if(wallclock) draw_text(ltime, ttll - text_width(ltime), top - 90);
            if(unsavededits) draw_text("U", ttll - text_width("U"), top - 90 - (wallclock ? 2*FONTH/2 : 0));
        }
        else
        {
            if(dbgpos)
            {
                pushfont("mono");
                formatstring(text)("%05.2f YAW", camera1->yaw);     draw_text(text, VIRTW*2 - ( text_width(text) + FONTH ), VIRTH*2 - 17*FONTH/2);
                formatstring(text)("%05.2f PIT", camera1->pitch);   draw_text(text, VIRTW*2 - ( text_width(text) + FONTH ), VIRTH*2 - 15*FONTH/2);
                formatstring(text)("%05.2f X  ", camera1->o.x);     draw_text(text, VIRTW*2 - ( text_width(text) + FONTH ), VIRTH*2 - 13*FONTH/2);
                formatstring(text)("%05.2f Y  ", camera1->o.y);     draw_text(text, VIRTW*2 - ( text_width(text) + FONTH ), VIRTH*2 - 11*FONTH/2);
                formatstring(text)("%05.2f Z  ", camera1->o.z);     draw_text(text, VIRTW*2 - ( text_width(text) + FONTH ), VIRTH*2 - 9*FONTH/2);
                popfont();
            }
            defformatstring(c_val)("fps %d", curfps);         draw_text(c_val, VIRTW*2 - ( text_width(c_val) + FONTH ), VIRTH*2 - 3*FONTH/2);

            if(wallclock) draw_text(ltime, VIRTW*2 - text_width(ltime) - FONTH, VIRTH*2 - 5*FONTH/2);
            if(unsavededits) draw_text("U", VIRTW*2 - text_width("U") - FONTH, VIRTH*2 - (wallclock ? 7 : 5)*FONTH/2);
        }
    }
    else if(wallclock) draw_text(ltime, VIRTW*2 - text_width(ltime) - FONTH, VIRTH*2 - 3*FONTH/2);

    // Build number (DS_BUILD, bumped every commit - see AGENTS.md).
    if(showbuild)
    {
        pushfont("mono");
        defformatstring(bstr)("build %d", DS_BUILD);
        draw_text(bstr, VIRTW*2 - (text_width(bstr) + FONTH/2), FONTH/2, 180, 200, 180, 160);
        popfont();
    }

    if(editmode && !hideeditinfopanel)
    {
        static int lasteditip = 0;
        static char *editip = NULL;
        if(!lasteditip || totalmillis - lasteditip > editinfopanelmillis)
        { // update edit info panel
            lasteditip = totalmillis;
            const char *editipfunc = getalias("updateeditinfopanel");
            DELSTRING(editip);
            editip = executeret(editipfunc);
        }
        if(editip && dimeditinfopanel)
        {
            int w, h;
            text_bounds(editip, w, h, -1);
            draw_text(editip, VIRTW*2 - w - FONTH, VIRTH*13/8 - h, 255, 255, 255, dimeditinfopanel);
        }
        dimeditinfopanel += elapsed;
        if(dimeditinfopanel > 255) dimeditinfopanel = 255;
    }

    if(!intermission && lastgametimeupdate!=0)
    {
        int cssec = (gametimecurrent+(lastmillis-lastgametimeupdate))/1000;
        int gtsec = cssec%60;
        int gtmin = cssec/60;
        if(gametimedisplay == 1)
        {
            int gtmax = gametimemaximum/60000;
            gtmin = gtmax - gtmin;
            if(gtsec!=0)
            {
                gtmin -= 1;
                gtsec = 60 - gtsec;
            }
        }
        formatstring(gtime)("%02d:%02d", gtmin, gtsec);
        if(gametimedisplay)
        {
            int tw = text_width(gtime);
            draw_text(gtime, VIRTW*2 - tw - 175, 42);
        }
    }

    if(m_bomb && !intermission)
    {
        int y = 20 + 2*FONTH;
        extern int bomb_roundlimit, bomb_halftime;
        int blimit = bomb_roundlimit > 0 ? bomb_roundlimit : 8;
        int htr = bomb_halftime > 0 ? bomb_halftime : (blimit > 1 ? blimit - 1 : 1);
        const char *halfinfo = bombinfo.round <= htr ? "1st Half" : "2nd Half";
        bool matchpoint = (bombinfo.wins[0] == blimit - 1 || bombinfo.wins[1] == blimit - 1);
        defformatstring(scoreline)("\f3T %d  \f7-  \f1%d CT   \f3Round %d (%s)%s",
            bombinfo.wins[0], bombinfo.wins[1], bombinfo.round, halfinfo, matchpoint ? " \f2[MATCH POINT]" : "");
        draw_text(scoreline, (VIRTW*2 - text_width(scoreline))/2, y, 255, 255, 255);

        const char *role = "spectating";
        if(team_isactive(player1->team))
            role = team_base(player1->team) == bombinfo.attackerteam ? "attacking" : "defending";
        defformatstring(roleline)("\f3you are %s", role);
        draw_text(roleline, (VIRTW*2 - text_width(roleline))/2, y + FONTH, 255, 255, 255);

        int elapsed = lastmillis - bombinfo.updatetime;
        string timerline;
        if(bombinfo.state == BOMB_WAIT)
        {
            const char *waitmsg = bombinfo.sites[0].x < 0 || bombinfo.sites[1].x < 0 ?
                "\f3this map has no CTF flag sites - bomb defusal cannot start" :
                "\f3waiting for at least one player on each team";
            draw_text(waitmsg, (VIRTW*2 - text_width(waitmsg))/2, y + 2*FONTH, 255, 255, 255);
        }
        else if(bombinfo.state == BOMB_PLANTED || bombinfo.state == BOMB_DEFUSING)
        {
            int remaining = max(0, bombinfo.timeremaining - elapsed);
            const char *sitename = (bombinfo.site == 0 ? "SITE A" : (bombinfo.site == 1 ? "SITE B" : "UNKNOWN"));
            formatstring(timerline)("\f3C4 PLANTED [%s] - %02d:%02d", sitename, remaining/60000, (remaining/1000)%60);
            draw_text(timerline, (VIRTW*2 - text_width(timerline))/2, y + 2*FONTH, 255, 255, 255);
        }
        else if(bombinfo.state == BOMB_LIVE)
        {
            int remaining = max(0, bombinfo.roundremaining - elapsed);
            formatstring(timerline)("\f3round time %02d:%02d", remaining/60000, (remaining/1000)%60);
            draw_text(timerline, (VIRTW*2 - text_width(timerline))/2, y + 2*FONTH, 255, 255, 255);
        }
        else if(bombinfo.state == BOMB_END)
        {
            draw_round_end_banner(VIRTW, 380);
        }

        if(bombinfo.state == BOMB_PLANTING || bombinfo.state == BOMB_DEFUSING)
        {
            int remaining = max(0, bombinfo.actionremaining - elapsed);
            int pct = bombinfo.actionduration > 0 ? 100 - (remaining * 100 / bombinfo.actionduration) : 0;
            if(pct < 0) pct = 0;
            else if(pct > 100) pct = 100;
            const char *sitename = (bombinfo.site == 0 ? "SITE A" : (bombinfo.site == 1 ? "SITE B" : "SITE ?"));
            defformatstring(actionline)("%s AT %s (%d%%)",
                bombinfo.state == BOMB_PLANTING ? "\f3PLANTING C4" :
                (bombinfo.actionduration <= 6000 ? "\f0DEFUSING WITH KIT [5s]" : "\f3DEFUSING WITHOUT KIT [10s]"),
                sitename,
                pct);
            draw_text(actionline, (VIRTW*2 - text_width(actionline))/2, y + 3*FONTH, 255, 255, 255);
        }

        const char *hint = NULL;
        string hintbuf;
        bool attacker = team_isactive(player1->team) && team_base(player1->team) == bombinfo.attackerteam;
        if(bombinfo.state == BOMB_LIVE && bombinfo.carrier == player1->clientnum)
        {
            int atsite = -1;
            loopi(2)
            {
                if(bombinfo.sites[i].x >= 0)
                {
                    float dx = player1->o.x - bombinfo.sites[i].x, dy = player1->o.y - bombinfo.sites[i].y;
                    if(dx*dx + dy*dy <= 16.0f) { atsite = i; break; }
                }
            }
            if(atsite >= 0)
            {
                formatstring(hintbuf)("\f0>>> [ BOMBSITE %c ] HOLD [E] TO PLANT BOMB <<<", atsite == 0 ? 'A' : 'B');
                hint = hintbuf;
            }
            else
            {
                hint = "\f1YOU HAVE THE BOMB - plant at Site A or Site B";
            }
        }
        else if(bombinfo.state == BOMB_PLANTED && team_isactive(player1->team) && team_base(player1->team) != bombinfo.attackerteam)
        {
            if(player1->o.dist(bombinfo.pos) <= 4.0f)
            {
                if(player1->has_defuse_kit)
                    hint = "\f0>>> HOLD [E] TO DEFUSE BOMB [WITH KIT: 5s] <<<";
                else
                    hint = "\f3>>> HOLD [E] TO DEFUSE BOMB [WITHOUT KIT: 10s] <<<";
            }
        }
        else if(bombinfo.state == BOMB_LIVE && bombinfo.carrier < 0 && bombinfo.dropped)
            hint = "\f3the bomb is on the ground";
        if(hint) draw_text(hint, (VIRTW*2 - text_width(hint))/2, y + 4*FONTH, 255, 255, 255);

        if(bombinfo.state == BOMB_LIVE && bombinfo.carrier >= 0 && bombinfo.carrier != player1->clientnum && (attacker || player1->team == TEAM_SPECT))
        {
            playerent *carrier = getclient(bombinfo.carrier);
            if(carrier)
            {
                defformatstring(bombline)("\f3bomb: \f1%s", colorname(carrier));
                draw_text(bombline, (VIRTW*2 - text_width(bombline))/2, y + 5*FONTH, 255, 255, 255);
            }
        }
    }

    // CS-Style Round MVP banner
    draw_mvp_banner(VIRTW, (bombinfo.state == BOMB_END) ? 570 : 220);

    // CS-Style Freeze-time countdown banner & Quick Loadout Selector UX
    if(is_freezetime() && !intermission)
    {
        int sec = max(1, (freezetime_end - lastmillis + 999) / 1000);
        defformatstring(fztext)("\f3[ FREEZE TIME: %d SECONDS ]", sec);
        int fzw = text_width(fztext);
        draw_text(fztext, (VIRTW*2 - fzw)/2, VIRTH*2 - 240, 255, 200, 40);

        const char *curgun = (player1->primary >= 0 && player1->primary < NUMGUNS) ? gunnames[player1->primary] : "Assault Rifle";
        defformatstring(curloadout)("\f2Equipped: \f1%s", curgun);
        draw_text(curloadout, (VIRTW*2 - text_width(curloadout))/2, VIRTH*2 - 200, 200, 255, 200);

        const char *fzsub = "\f7Quick Select: \f1[1] \f7Rifle  \f1[2] \f7Sniper  \f1[3] \f7SMG  \f1[4] \f7Shotgun  \f1[5] \f7Carbine  |  \f1[B] \f7Menu";
        draw_text(fzsub, (VIRTW*2 - text_width(fzsub))/2, VIRTH*2 - 160, 240, 240, 240);
    }

    if(hidevote < 2 && multiplayer(NULL))
    {
        extern votedisplayinfo *curvote;

        if(curvote && curvote->millis >= totalmillis && !(hidevote == 1 && curvote->localplayervoted && curvote->result == VOTE_NEUTRAL))
        {
            const int left = 2 * HUDPOS_X_BOTTOMLEFT, top = VIRTH;
            defformatstring(str)("%s called a vote:", curvote->owner ? colorname(curvote->owner) : "");
            draw_text(str, left, top + 240, 255, 255, 255, votealpha);
            draw_text(curvote->desc, left, top + 320, 255, 255, 255, votealpha);
            draw_text("----", left, top + 400, 255, 255, 255, votealpha);
            formatstring(str)("%d yes vs. %d no", curvote->stats[VOTE_YES], curvote->stats[VOTE_NO]);
            draw_text(str, left, top + 480, 255, 255, 255, votealpha);

            switch(curvote->result)
            {
                case VOTE_NEUTRAL:
                    drawvoteicon(left, top, 0, 0, false);
                    if(!curvote->localplayervoted)
                        draw_text("\f3press F1/F2 to vote yes or no", left, top+560, 255, 255, 255, votealpha);
                    break;
                default:
                    drawvoteicon(left, top, (curvote->result-1)&1, 1, false);
                    formatstring(str)("\f3vote %s", curvote->result == VOTE_YES ? "PASSED" : "FAILED");
                    draw_text(str, left, top + 560, 255, 255, 255, votealpha);
                    break;
            }
        }
    }
    //else draw_textf("%c%d here F1/F2 will be praised during a vote", 20*2, VIRTH+560, '\f', 0); // see position (left/top) setting in block above

    if(menu) rendermenu();
    else if(command)
	{
		int offsetx = 40 + ((editmode && (showeditingsettings >= 2 || keepshowingeditingsettingstill)) ? ((showeditingsettings == 2 && keepshowingeditingsettingstill == 0) ? 2*VIRTW/32 : VIRTW/4) : 0);
		renderdoc(offsetx, VIRTH, max(commandh*2 - VIRTH, 0));
	}

    if(!hidespecthud && !menu && p->state==CS_DEAD && p->spectatemode<=SM_DEATHCAM)
    {
        glLoadIdentity();
        glOrtho(0, VIRTW*3/2, VIRTH*3/2, 0, -1, 1);
        const int left = (VIRTW)*3/2, top = (VIRTH*3/2)*3/4;
        draw_textf("SPACE to change view", left - (text_width("SCROLL to change player") + FONTH/2), top);
        if(multiplayer(NULL) || watchingdemo) draw_textf("SCROLL to change player", left - (text_width("SCROLL to change player") + FONTH/2), top+80);
    }

    if(editmode)
    {
        extern void renderhudtexturepreviews();
        extern void rendereditingsettings();
        renderhudtexturepreviews();
        rendereditingsettings();
    }

    if(ispaused)
    {
        glLoadIdentity();
        const char* matchpaused = "MATCH PAUSED";
        const double matchpausedfontfactor = 3 / 2.0f;
        glOrtho(0, VIRTW * matchpausedfontfactor, VIRTH * matchpausedfontfactor, 0, -1, 1);
        const int left = (VIRTW * matchpausedfontfactor) / 2 - text_width(matchpaused) / 2;
        const int top = (VIRTH * matchpausedfontfactor) * 5 / 6;
        draw_text(matchpaused, left, top);
    }

    /* * /
    glLoadIdentity();
    glOrtho(0, VIRTW*3/2, VIRTH*3/2, 0, -1, 1);
    const int tbMSGleft = (VIRTW*3/2)*5/6;
    const int tbMSGtop = (VIRTH*3/2)*7/8;
    draw_textf("!TEST BUILD!", tbMSGleft, tbMSGtop);
    / * */

    if(showspeed && !menu)
    {
        glLoadIdentity();
        glPushMatrix();
        glOrtho(0, VIRTW, VIRTH, 0, -1, 1);
        glScalef(0.8, 0.8, 1);
        draw_textf("Speed: %.2f", VIRTW/2, VIRTH, p->vel.magnitudexy());
        glPopMatrix();
    }

    if(!hidespecthud && spectating && player1->spectatemode!=SM_DEATHCAM)
    {
        glLoadIdentity();
        glOrtho(0, VIRTW*2, VIRTH*2, 0, -1, 1);
        int virtposx = (VIRTW*2)/40;
        int virtposy = (VIRTH*2)/10;
        const char *specttext = "GHOST";
        if(player1->team == TEAM_SPECT) specttext = "GHOST";
        else if(player1->team == TEAM_CLA_SPECT) specttext = "[Terrorists]";
        else if(player1->team == TEAM_RVSF_SPECT) specttext = "[CT]";
        draw_text(specttext, virtposx, virtposy*7);

        extern bool smoverviewflyforbidden();
        int lastvalid = smoverviewflyforbidden() ? SM_FLY : SM_OVERVIEW;
        int smprev = player1->spectatemode > SM_FOLLOW1ST ? (player1->spectatemode - 1) : lastvalid;
        int smnext = player1->spectatemode < lastvalid ? (player1->spectatemode + 1) : SM_FOLLOW1ST;
        int gtoffx = 250; // static offset /hoping/ to be longer than the longest(!font?) specttext
        draw_textf("\fZ%s", virtposx + gtoffx, virtposy*7 - FONTH, ghoststrings[smprev]);
        draw_textf("\fY%s", virtposx + gtoffx, virtposy*7, ghoststrings[player1->spectatemode]);
        draw_textf("\fZ%s", virtposx + gtoffx, virtposy*7 + FONTH, ghoststrings[smnext]);

        if(is_spect)
        {
            defformatstring(name)("Player %s [cn:%d]", colorname(players[player1->followplayercn]), player1->followplayercn);
            draw_text(name, virtposx, virtposy*8);
        }
    }

    if(p->state == CS_ALIVE || (p->state == CS_DEAD && p->spectatemode == SM_DEATHCAM))
    {
        glLoadIdentity();
        glOrtho(0, VIRTW/2, VIRTH/2, 0, -1, 1);

        if(p->state == CS_ALIVE)
        {
            if(p == player1 && !intermission && can_buy(p))
            {
                int secs_left = max(0, (10000 - (lastmillis - p->lastspawn) + 999) / 1000);
                defformatstring(buyinfo)("\f0[BUY ZONE: Press B (%ds)]", secs_left);
                draw_text(buyinfo, 48, 760);
            }
            int badge_x = 48;
            if(p->has_defuse_kit && team_base(p->team) == 1)
            {
                draw_text("\f0[KIT]", badge_x, 790);
                badge_x += 65;
            }
            if(p->armour > 0)
            {
                if(p->has_helmet) draw_text("\f0[HELMET]", badge_x, 790);
                else draw_text("\f4[KEVLAR]", badge_x, 790);
            }
            pushfont("huddigits");
            draw_textf("%d", HUDPOS_HEALTH + HUDPOS_NUMBERSPACING, 823, p->health);
            draw_textf("%d", HUDPOS_ARMOUR + HUDPOS_NUMBERSPACING, 823, p->armour);
            if(p->weaponsel && valid_weapon(p->weaponsel->type))
            {
                glMatrixMode(GL_MODELVIEW);
                if (p->weaponsel->type!=GUN_GRENADE) p->weaponsel->renderstats();
                else if (p->prevweaponsel->type==GUN_AKIMBO || p->prevweaponsel->type==GUN_PISTOL) p->weapons[p->akimbo ? GUN_AKIMBO : GUN_PISTOL]->renderstats();
                else p->weapons[getprevweaponsel(p)]->renderstats();
                if(p->mag[GUN_GRENADE]) p->weapons[GUN_GRENADE]->renderstats();
                glMatrixMode(GL_PROJECTION);
            }
            popfont();
        }

        if((m_flags_ || m_teammode) && !hideteamscorehud)
        {
            glLoadIdentity();
            glOrtho(0, VIRTW, VIRTH, 0, -1, 1);
            glColor4f(1.0f, 1.0f, 1.0f, 0.2f);
            turn_on_transparency(255);
            int scores[4], offs = m_flags_ ? 0 : 2;
            calcteamscores(scores);
            const char *cc = scores[offs] > 99 || scores[offs + 1] > 99 ? "31" : "55";

            if(!offs || scores[2] || scores[3]) loopi(2) // flag state or frag-counter
            {
                bool inbase = flaginfos[i].state == CTFF_INBASE || offs;
                int icon_sz = 110;
                int base_x = VIRTW - 245;
                int icon_x = base_x + i * (icon_sz + 10);
                int icon_y = VIRTH - 145;
                int text_y = icon_y - 45;
                drawctficon(icon_x, icon_y, icon_sz, i + (inbase || flagscorehudtransparency == 2 ? 0 : 2), offs / 2, 1/4.0f, inbase || !flagscorehudtransparency ? 255 : 100);
                if(m_teammode)
                {
                    defformatstring(count)("\f%c%d", cc[i], scores[i + offs]);
                    int countwidth = text_width(count);
                    draw_text(count, icon_x + (icon_sz - countwidth) / 2, text_y);
                }
            }
            if(!offs)
            {
                // big flag-stolen icon
                int ft = 0;
                if((flaginfos[0].state==CTFF_STOLEN && flaginfos[0].actor == p && flaginfos[0].ack) ||
                   (flaginfos[1].state==CTFF_STOLEN && flaginfos[1].actor == p && flaginfos[1].ack && ++ft))
                {
                    drawctficon(VIRTW-225-10, VIRTH*5/8, 225, ft, 1, 1/2.0f, (sinf(lastmillis/100.0f)+1.0f) *128);
                }
            }
        }
    }

    if(!hidehudmsgs) hudmsgs.render();
    voicehudrender();

    glLoadIdentity();
    glOrtho(0, VIRTW, VIRTH, 0, -1, 1);
    if(m_flags_ && player1->spectatemode==SM_OVERVIEW && overviewflags==2)
    {
        float iconsize = radarentsize/0.2f;
        vec coordtrans = vec(VIRTW/(1.0f*clmapdims.xspan+4), VIRTH/(1.0f*clmapdims.yspan+4), 1); // compare orthd for SM_OVERVIEW in setperspective()
        vec coordcenter = vec(clmapdims.x1+clmapdims.xspan/2,clmapdims.y1+clmapdims.yspan/2,0);
        bool axisxoff = clmapdims.xspan < clmapdims.yspan; // the axis of the not-gdim coordspan needs fixing
        float axisscale = (1000.0f / (axisxoff ? (clmapdims.yspan/(1.0f*clmapdims.xspan)) : (clmapdims.xspan/(1.0f*clmapdims.yspan))))/1000.0f; // not used if !axisdiff
        if(axisxoff)
        {
            coordtrans.x *= axisscale;
        }else{
            coordtrans.y *= axisscale;
        }
        glColor4f(1.0f, 1.0f, 1.0f, (sinf(lastmillis / 100.0f) + 1.0f) / 2.0f);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        loopi(2) // flag items
        {
            flaginfo &f = flaginfos[i];
            entity *e = f.flagent;
            bool hasflagent = e && e->x != -1 && e->y != -1; // no base for flagentitydummies (HTF on maps without bases)
            if(hasflagent)
            {
                vec pos = vec((e->x-coordcenter.x)*coordtrans.x, (e->y-coordcenter.y)*coordtrans.y, 0);
                drawradarent(pos.x+VIRTW/2, pos.y+VIRTH/2, 0, m_ktf ? 2 : f.team, 3, iconsize, false); // draw bases
            }
            if((f.state == CTFF_INBASE && hasflagent) || f.state == CTFF_DROPPED)
            {
                vec cpos = vec((f.pos.x-coordcenter.x)*coordtrans.x, (f.pos.y-coordcenter.y)*coordtrans.y, f.pos.z);
                float flgoff=fabs(radarentsize*2.1f);
                drawradarent(cpos.x+flgoff+VIRTW/2, cpos.y-flgoff+VIRTH/2, 0, 3, m_ktf ? 2 : f.team, iconsize, false); // draw on entity pos or whereever dropped
            }
            if(f.state == CTFF_STOLEN)
            {
                float d2c = 1.6f * radarentsize/16.0f;
                vec apos(d2c, -d2c, 0);
                if(f.actor)
                {
                    apos.add(f.actor->o).sub(coordcenter);
                    bool tm = i != team_base(player1->team);
                    if(m_htf) tm = !tm;
                    else if(m_ktf) tm = true;
                    if(tm)
                    {
                        apos.x *= coordtrans.x;
                        apos.y *= coordtrans.y;
                        drawradarent(apos.x+VIRTW/2, apos.y+VIRTH/2, 0, 3, m_ktf ? 2 : f.team, iconsize, true); // draw near flag thief
                    }
                }
            }
        }
    }
    if(command)
    {
        glEnable(GL_BLEND);
        rendercommand(HUDPOS_X_BOTTOMLEFT, HUDPOS_Y_BOTTOMLEFT, VIRTW - FONTH);
    }

    // Flashbang blindness screen overlay
    if(p == player1 && p->flashendmillis > lastmillis)
    {
        float total = (float)(p->flashendmillis - p->flashstartmillis);
        float remain = (float)(p->flashendmillis - lastmillis);
        float alpha = clamp(remain / (total * 0.7f), 0.0f, 1.0f);
        if(alpha > 0.01f)
        {
            glEnable(GL_BLEND);
            glDisable(GL_TEXTURE_2D);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            glColor4f(1.0f, 1.0f, 1.0f, alpha);
            glMatrixMode(GL_PROJECTION);
            glLoadIdentity();
            glOrtho(0, VIRTW, VIRTH, 0, -1, 1);
            glBegin(GL_QUADS);
            glVertex2f(0, 0);
            glVertex2f(VIRTW, 0);
            glVertex2f(VIRTW, VIRTH);
            glVertex2f(0, VIRTH);
            glEnd();
        }
    }

    glDisable(GL_BLEND);
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_DEPTH_TEST);

    glMatrixMode(GL_MODELVIEW);
}


Texture *startscreen = NULL;

void loadingscreen(const char *fmt, ...)
{
    if(!startscreen) startscreen = textureload("packages/misc/startscreen.png", 3);

    glEnable(GL_TEXTURE_2D);
    glDisable(GL_DEPTH_TEST);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, VIRTW, VIRTH, 0, -1, 1);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    glClearColor(0, 0, 0, 1);
    glColor3f(1, 1, 1);

    loopi(fmt ? 1 : 2)
    {
        glClear(GL_COLOR_BUFFER_BIT);
        quad(startscreen->id, (VIRTW-VIRTH)/2, 0, VIRTH, 0, 0, 1);
        if(fmt)
        {
            glEnable(GL_BLEND);
            defvformatstring(str, fmt, fmt);
            int w = text_width(str);
            draw_text(str, w>=VIRTW ? 0 : (VIRTW-w)/2, VIRTH*3/4);
            glDisable(GL_BLEND);
        }
        SDL_GL_SwapWindow(screen);
    }

    glDisable(GL_TEXTURE_2D);
    glEnable(GL_DEPTH_TEST);
}

static void bar(float bar, int o, float r, float g, float b)
{
    int side = 2*FONTH;
    float x1 = side, x2 = bar*(VIRTW*1.2f-2*side)+side;
    float y1 = o*FONTH;
    glColor3f(0.3f, 0.3f, 0.3f);
    glBegin(GL_TRIANGLE_STRIP);
    loopk(10)
    {
       float c = 1.2f*cosf(PI/2 + k/9.0f*PI), s = 1 + 1.2f*sinf(PI/2 + k/9.0f*PI);
       glVertex2f(x2 - c*FONTH, y1 + s*FONTH);
       glVertex2f(x1 + c*FONTH, y1 + s*FONTH);
    }
    glEnd();

    glColor3f(r, g, b);
    glBegin(GL_TRIANGLE_STRIP);
    loopk(10)
    {
       float c = cosf(PI/2 + k/9.0f*PI), s = 1 + sinf(PI/2 + k/9.0f*PI);
       glVertex2f(x2 - c*FONTH, y1 + s*FONTH);
       glVertex2f(x1 + c*FONTH, y1 + s*FONTH);
    }
    glEnd();
}

void show_out_of_renderloop_progress(float bar1, const char *text1, float bar2, const char *text2)   // also used during loading
{
    c2skeepalive();

    glDisable(GL_DEPTH_TEST);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0, VIRTW*1.2f, VIRTH*1.2f, 0, -1, 1);

    glLineWidth(3);

    if(text1)
    {
        bar(1, 1, 0.1f, 0.1f, 0.1f);
        if(bar1>0) bar(bar1, 1, 0.2f, 0.2f, 0.2f);
    }

    if(bar2>0)
    {
        bar(1, 3, 0.1f, 0.1f, 0.1f);
        bar(bar2, 3, 0.2f, 0.2f, 0.2f);
    }

    glLineWidth(1);

    glEnable(GL_BLEND);
    glEnable(GL_TEXTURE_2D);

    if(text1) draw_text(text1, 2*FONTH, 1*FONTH + FONTH/2);
    if(bar2>0) draw_text(text2, 2*FONTH, 3*FONTH + FONTH/2);

    glDisable(GL_TEXTURE_2D);
    glDisable(GL_BLEND);

    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();

    glEnable(GL_DEPTH_TEST);
    SDL_GL_SwapWindow(screen);
}
