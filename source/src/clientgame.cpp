// clientgame.cpp: core game related stuff

#include "cube.h"
#include "bot/bot.h"

int nextmode = 0;   // nextmode becomes gamemode after next map load
VAR(gamemode, 1, 0, 0);
VARP(modeacronyms, 0, 1, 1);

flaginfo flaginfos[2];
bombinfo_s bombinfo;
entitystats_s clentstats;
mapdim_s clmapdims;     // min/max X/Y and delta X/Y and min/max Z

void mode(int *n)
{
    nextmode = *n;
}
COMMAND(mode, "i");

bool intermission = false;
int arenaintermission = 0;
struct serverstate servstate = { 0 };

playerent *player1 = newplayerent();          // our client
vector<playerent *> players;                  // other clients

int lastmillis = 0, totalmillis = 0, skipmillis = 0;
int lasthit = 0;
int curtime = 0;
string clientmap = "";
int spawnpermission = SP_WRONGMAP;
int ispaused = 0;

char *getclientmap() { return clientmap; }

int getclientmode() { return gamemode; }

extern bool sendmapidenttoserver;

void setskin(playerent *pl, int skin, int team)
{
    if(!pl) return;
    pl->setskin(team, skin);
}

bool duplicatename(playerent *d, char *name = NULL)
{
    if(!name) name = d->name;
    if(d!=player1 && !strcmp(name, player1->name) && !watchingdemo) return true;
    if(!strcmp(name, "you")) return true;
    loopv(players) if(players[i] && d!=players[i] && !strcmp(name, players[i]->name)) return true;
    return false;
}

char *colorname(playerent *d, char *name, const char *prefix)
{
    if(!name) name = d->name;
    bool isdname = duplicatename(d, name);
    if(name[0] && !isdname && !getigraph(name + 1)) return name;
    static string cname[4];
    string cnum = "";
    static int num = 0;
    num = (num + 1) % 4;
    if(!name[0] || isdname) formatstring(cnum)(" \f6(%d)", d->clientnum);
    formatstring(cname[num])("%s%s\fs%s\fr", prefix, name, cnum);
    return cname[num];
}

char *colorping(int ping)
{
    static string cping;
    formatstring(cping)("\fs\f%d%d\fr", ping <= 500 ? 0 : ping <= 1000 ? 2 : 3, ping);
    return cping;
}

char *colorpj(int pj)
{
    static string cpj;
    formatstring(cpj)("\fs\f%d%d\fr", pj <= 90 ? 0 : pj <= 170 ? 2 : 3, pj);
    return cpj;
}

const char *highlight(const char *text)
{
    static char result[MAXTRANS + 10];
    const char *marker = getalias("HIGHLIGHT"), *sep = " ,;:!\"'";
    if(!marker || !strstr(text, player1->name)) return text;
    defformatstring(subst)("\fs%s%s\fr", marker, player1->name);
    char *temp = newstring(text);
    char *b, *s = strtok_r(temp, sep, &b), *l = temp, *c, *r = result;
    result[0] = '\0';
    while(s)
    {
        if(!strcmp(s, player1->name))
        {
            if(MAXTRANS - strlen(result) > strlen(subst) + (s - l))
            {
                for(c = l; c < s; c++) *r++ = text[c - temp];
                *r = '\0';
                strcat(r, subst);
            }
            l = s + strlen(s);
        }
        s = strtok_r(NULL, sep, &b);
    }
    if(MAXTRANS - strlen(result) > strlen(text) - (l - temp)) strcat(result, text + (l - temp));
    delete[] temp;
    return *result ? result : text;
}

void ignore(int *cn)
{
    playerent *d = getclient(*cn);
    if(d && d != player1) d->ignored = true;
}
COMMAND(ignore, "i");

void listignored()
{
    string pl;
    pl[0] = '\0';
    loopv(players) if(players[i] && players[i]->ignored) concatformatstring(pl, ", %s", colorname(players[i]));
    if(*pl) conoutf("ignored players: %s", pl + 2);
    else conoutf("no players are ignored");
}
COMMAND(listignored, "");

void clearignored(int *cn)
{
    loopv(players) if(players[i] && (*cn < 0 || *cn == i)) players[i]->ignored = false;
}
COMMAND(clearignored, "i");

void muteplayer(int *cn)
{
    playerent *d = getclient(*cn);
    if(d && d != player1) d->muted = true;
}
COMMAND(muteplayer, "i");

void listmuted()
{
    string pl;
    pl[0] = '\0';
    loopv(players) if(players[i] && players[i]->muted) concatformatstring(pl, ", %s", colorname(players[i]));
    if(*pl) conoutf("muted players: %s", pl + 2);
    else conoutf("no players are muted");
}
COMMAND(listmuted, "");

void clearmuted(char *cn)
{
    loopv(players) if(players[i] && (*cn < 0 || *cn == i)) players[i]->muted = false;
}
COMMAND(clearmuted, "i");

void newname(const char *name)
{
    if(name[0])
    {
        string tmpname;
        filtertext(tmpname, name, FTXT__PLAYERNAME, MAXNAMELEN);
        exechook(HOOK_SP, "onNameChange", "%d \"%s\"", player1->clientnum, tmpname);
        copystring(player1->name, tmpname);//12345678901234//
        if(!player1->name[0]) copystring(player1->name, "unarmed");
        updateclientname(player1);
        addmsg(SV_SWITCHNAME, "rs", player1->name);
    }
    else conoutf("your name is: %s", player1->name);
}
COMMANDN(name, newname, "s");

SVARFF(curname, { curname = exchangestr(curname, player1->name); }, {} );

int teamatoi(const char *name)
{
    if(!name || !*name) return -1;
    if(!strcasecmp(name, "ct") || !strcasecmp(name, "counter-terrorists") || !strcasecmp(name, "counter-terrorist") || !strcasecmp(name, "rvsf") || !strcmp(name, "1")) return TEAM_RVSF;
    if(!strcasecmp(name, "t") || !strcasecmp(name, "terrorists") || !strcasecmp(name, "terrorist") || !strcasecmp(name, "cla") || !strcmp(name, "0")) return TEAM_CLA;
    if(!strcasecmp(name, "ct-spect") || !strcasecmp(name, "rvsf-spect") || !strcasecmp(name, "ctspc") || !strcmp(name, "3")) return TEAM_RVSF_SPECT;
    if(!strcasecmp(name, "t-spect") || !strcasecmp(name, "terrorists-spect") || !strcasecmp(name, "cla-spect") || !strcasecmp(name, "tspc") || !strcmp(name, "2")) return TEAM_CLA_SPECT;
    if(!strcasecmp(name, "spectator") || !strcasecmp(name, "spect") || !strcmp(name, "4")) return TEAM_SPECT;
    return getlistindex(name, teamnames, true, -1);
}

void newteam(char *name)
{
    if(*name)
    {
        int nt = teamatoi(name);
        if(nt == player1->team) return; // same team
        if(!team_isvalid(nt)) { conoutf("\f3\"%s\" is not a valid team name or number", name); return; }
        if(player1->state == CS_EDITING) conoutf("you can't change team while editing");
        else addmsg(SV_SWITCHTEAM, "ri", nt);
    }
    else conoutf("your team is: %s", team_string(player1->team));
}
COMMANDN(team, newteam, "s");

void benchme()
{
    if(team_isactive(player1->team) && servstate.mastermode == MM_MATCH)
        addmsg(SV_SWITCHTEAM, "ri", team_tospec(player1->team));
}
COMMAND(benchme, "");

int _setskin(int s, int t)
{
    setskin(player1, s, t);
    addmsg(SV_SWITCHSKIN, "rii", player1->skin(0), player1->skin(1));
    return player1->skin(t);
}

COMMANDF(skin_cla, "i", (int *s) { intret(_setskin(*s, TEAM_CLA)); });
COMMANDF(skin_rvsf, "i", (int *s) { intret(_setskin(*s, TEAM_RVSF)); });
COMMANDF(skin, "i", (int *s) { intret(_setskin(*s, player1->team)); });

void curmodeattr(char *attr)
{
    if(!strcmp(attr, "team")) { intret(m_teammode); return; }
    else if(!strcmp(attr, "arena")) { intret(m_arena); return; }
    else if(!strcmp(attr, "flag")) { intret(m_flags_); return; }
    else if(!strcmp(attr, "bomb")) { intret(m_bomb); return; }
    else if(!strcmp(attr, "bot")) { intret(m_botmode); return; }
    intret(0);
}
COMMAND(curmodeattr, "s");

COMMANDF(isclient, "i", (int *cn) { intret(getclient(*cn) != NULL ? 1 : 0); } );
COMMANDF(curmastermode, "", (void) { intret(servstate.mastermode); });
COMMANDF(curautoteam, "", (void) { intret(servstate.autoteam); });
COMMANDF(curpausemode, "", (void) { intret(ispaused); });
COMMANDF(curmap, "", (void) { result(behindpath(getclientmap())); });
COMMANDF(curplayers, "", (void) { intret(players.length() + 1); });
VARP(showscoresondeath, 0, 1, 1);
VARP(autoscreenshot, 0, 0, 1);

void stopdemo()
{
    if(watchingdemo) enddemoplayback();
    else conoutf("not playing a demo");
}
COMMAND(stopdemo, "");

// macros for playerinfo() & teaminfo(). Use this to replace pstats_xxx ?
#define ATTR_INT(name, attribute)    if(!strcmp(attr, #name)) { intret(attribute); return; }
#define ATTR_FLOAT(name, attribute)  if(!strcmp(attr, #name)) { floatret(attribute); return; }
#define ATTR_STR(name, attribute)    if(!strcmp(attr, #name)) { result(attribute); return; }

void playerinfo(int *cn, const char *attr)
{
    if(!*attr || !attr) return;

    int clientnum = *cn; // get player clientnum
    playerent *p = clientnum < 0 ? player1 : getclient(clientnum);
    if(!p)
    {
        if(!m_botmode && multiplayer(NULL)) // bot clientnums are still glitchy, causing this message to sometimes appear in offline/singleplayer when it shouldn't??? -Bukz 2012may
            conoutf("invalid clientnum cn: %d attr: %s", clientnum, attr);
        return;
    }

    if(p == player1)
    {
        ATTR_INT(magcontent, p->weaponsel->mag);
        ATTR_INT(ammo, p->weaponsel->ammo);
        ATTR_INT(primary, p->primary);
        ATTR_INT(curweapon, p->weaponsel->type);
        ATTR_INT(nextprimary, p->nextprimary);
    }

    if(p == player1
        || (team_base(p->team) == team_base(player1->team) && m_teammode)
        || player1->team == TEAM_SPECT
        || m_coop)
    {
        ATTR_INT(health, p->health);
        ATTR_INT(armour, p->armour);
        ATTR_INT(attacking, p->attacking);
        ATTR_INT(scoping, p->scoping);
        ATTR_FLOAT(x, p->o.x);
        ATTR_FLOAT(y, p->o.y);
        ATTR_FLOAT(z, p->o.z);
    }
    ATTR_STR(name, p->name);
    ATTR_INT(team, p->team);
    ATTR_INT(ping, p->ping);
    ATTR_INT(pj, p->plag);
    ATTR_INT(state, p->state);
    ATTR_INT(role, p->clientrole);
    ATTR_INT(frags, p->frags);
    ATTR_INT(flags, p->flagscore);
    ATTR_INT(deaths, p->deaths);
    ATTR_INT(tks, p->tks);
    ATTR_INT(alive, p->state == CS_ALIVE ? 1 : 0);
    ATTR_INT(spect, p->team == TEAM_SPECT || p->spectatemode == SM_FLY ? 1 : 0);
    ATTR_INT(cn, p->clientnum); // only useful to get player1's client number.
    ATTR_INT(skin_cla, p->skin(TEAM_CLA));
    ATTR_INT(skin_rvsf, p->skin(TEAM_RVSF));
    ATTR_INT(skin, p->skin(player1->team));

    string addrstr;
    iptoa(p->address, addrstr);
    ATTR_STR(ip, addrstr);

    conoutf("invalid attribute: %s", attr);
}

void playerinfolocal(const char *attr)
{
    int cn = -1;
    playerinfo(&cn, attr);
}

COMMANDN(player, playerinfo, "is");
COMMANDN(player1, playerinfolocal, "s");

void teaminfo(const char *team, const char *attr)
{
    if(!team || !attr || !m_teammode) return;
    int t = teamatoi(team); // get player clientnum
    if(!team_isactive(t))
    {
        conoutf("invalid team: %s", team);
        return;
    }
    int t_flags = 0;
    int t_frags = 0;
    int t_deaths = 0;

    string teammembers = "";

    loopv(players) if(players[i] && players[i]->team == t)
    {
        t_frags += players[i]->frags;
        t_deaths += players[i]->deaths;
        t_flags += players[i]->flagscore;
        concatformatstring(teammembers, "%d ", players[i]->clientnum);
    }

    loopv(discscores) if(discscores[i].team == t)
    {
        t_frags += discscores[i].frags;
        t_deaths += discscores[i].deaths;
        t_flags += discscores[i].flags;
    }

    if(player1->team == t)
    {
        t_frags += player1->frags;
        t_deaths += player1->deaths;
        t_flags += player1->flagscore;
        concatformatstring(teammembers, "%d ", player1->clientnum);
    }

    ATTR_INT(flags, t_flags);
    ATTR_INT(frags, t_frags);
    ATTR_INT(deaths, t_deaths);
    ATTR_STR(name, team_string(t));
    ATTR_STR(players, teammembers);
    conoutf("invalid attribute: %s", attr);
}

COMMAND(teaminfo, "ss");

const char *currentserver(int i) // [client version]
{
    static string curSRVinfo;
    // using the curpeer directly we can get the info of our currently connected server
    string r;
    r[0] = '\0';
    if(curpeer)
    {
        switch(i)
        {
            case 1: // IP
            {
                uchar *ip = (uchar *)&curpeer->address.host;
                formatstring(r)("%d.%d.%d.%d", ip[0], ip[1], ip[2], ip[3]);
                break;
            }
            case 2: // HOST
            {
                char hn[1024];
                formatstring(r)("%s", (enet_address_get_host(&curpeer->address, hn, sizeof(hn))==0) ? hn : "unknown");
                break;
            }
            case 3: // PORT
            {
                formatstring(r)("%d", curpeer->address.port);
                break;
            }
            case 4: // STATE
            {
                const char *statenames[] =
                {
                    "disconnected",
                    "connecting",
                    "acknowledging connect",
                    "connection pending",
                    "connection succeeded",
                    "connected",
                    "disconnect later",
                    "disconnecting",
                    "acknowledging disconnect",
                    "zombie"
                };
                if(curpeer->state>=0 && curpeer->state<int(sizeof(statenames)/sizeof(statenames[0])))
                    copystring(r, statenames[curpeer->state]);
                break; // 5 == Connected (compare ../enet/include/enet/enet.h +165)
            }
            // CAUTION: the following are only filled if the serverbrowser was used or the scoreboard shown
            // SERVERNAME
            case 5: { serverinfo *si = getconnectedserverinfo(); if(si) copystring(r, si->name); break; }
            // DESCRIPTION (3)
            case 6: { serverinfo *si = getconnectedserverinfo(); if(si) copystring(r, si->sdesc); break; }
            case 7: { serverinfo *si = getconnectedserverinfo(); if(si) copystring(r, si->description); break; }
            // CAUTION: the following is only the last full-description _seen_ in the serverbrowser!
            case 8: { serverinfo *si = getconnectedserverinfo(); if(si) copystring(r, si->full); break; }
            // just IP & PORT as default response - always available, no lookup-delay either
             default:
            {
                uchar *ip = (uchar *)&curpeer->address.host;
                formatstring(r)("%d.%d.%d.%d %d", ip[0], ip[1], ip[2], ip[3], curpeer->address.port);
                break;
            }
        }
    }
    copystring(curSRVinfo, r);
    return curSRVinfo;
}

COMMANDF(curserver, "i", (int *i) { result(currentserver(*i)); });

COMMANDF(getmode, "i", (int *acr) { result(modestr(gamemode, *acr != 0)); });

void deathstate(playerent *pl)
{
    pl->state = CS_DEAD;
    pl->spectatemode = SM_DEATHCAM;
    pl->lastdeath = pl->lastpain = lastmillis;
    pl->move = pl->strafe = 0;
    pl->pitch = pl->roll = pl->movroll = pl->effroll = 0;
    pl->attacking = false;
    pl->weaponsel->onownerdies();

    if(pl==player1)
    {
        if(showscoresondeath) showscores(true);
        setscope(false);
        if(editmode) toggleedit(true);
        if(pl->team == TEAM_SPECT) spectatemode(SM_FLY);
        else if(team_isspect(pl->team)) spectatemode(SM_FOLLOW1ST);
        if(pl->spectatemode == SM_DEATHCAM) addmsg(SV_SPECTCN, "ri", (player1->followplayercn = FPCN_DEATHCAM));
    }
    else pl->resetinterp();
}

void spawnstate(playerent *d)              // reset player state not persistent accross spawns
{
    d->respawn();
    d->spawnstate(gamemode);
    if(d==player1)
    {
        setscope(false);
    }
    if(d->deaths==0) d->resetstats();
}

playerent *newplayerent()                 // create a new blank player
{
    playerent *d = new playerent;
    d->lastupdate = totalmillis;
    setskin(d, rnd(4));
    weapon::equipplayer(d); // flowtron : avoid overwriting d->spawnstate(gamemode) stuff from the following line (this used to be called afterwards)
    spawnstate(d);
    return d;
}

botent *newbotent()                 // create a new blank player
{
    botent *d = new botent;
    d->lastupdate = totalmillis;
    setskin(d, rnd(4));
    weapon::equipplayer(d);
    spawnstate(d); // move like above
    int nextcn = 0;
    bool lukin = true;
    while(lukin)
    {
        bool used = nextcn==getclientnum();
        loopv(players) if(!used && players[i]) if(players[i]->clientnum==nextcn) used = true;
        if(!used) lukin = false; else nextcn++;
    }
    loopv(players) if(i!=getclientnum() && !players[i])
    {
        players[i] = d;
        d->clientnum = nextcn;
        return d;
    }
    if(players.length()==getclientnum()) players.add(NULL);
    d->clientnum = nextcn;
    players.add(d);
    return d;
}

void freebotent(botent *d)
{
    loopv(players) if(players[i]==d)
    {
        DELETEP(players[i]);
        players.remove(i);
    }
}

VAR(lastpm, 1, -1, 0);
void zapplayer(playerent *&d)
{
    if(d && d->clientnum == lastpm) lastpm = -1;
    if(d == (playerent *)camera1) resetcamera();
    DELETEP(d);
}

void movelocalplayer()
{
    if(ispaused && player1->state == CS_ALIVE) return;
    if(!player1->allowmove())
    {
        if(lastmillis-player1->lastpain<2000)
        {
            player1->move = player1->strafe = 0;
            moveplayer(player1, 10, false);
        }
    }
    else if(!intermission)
    {
        moveplayer(player1, 10, true);
        checkitems(player1);
    }
}

// use physics to extrapolate player position
VARP(smoothmove, 0, 75, 100);
VARP(smoothdist, 0, 8, 16);

void predictplayer(playerent *d, bool move)
{
    d->o = d->newpos;
    d->o.z += d->eyeheight;
    d->yaw = d->newyaw;
    d->pitch = d->newpitch;
    if(move)
    {
        moveplayer(d, 1, false);
        d->newpos = d->o;
        d->newpos.z -= d->eyeheight;
    }
    float k = 1.0f - float(lastmillis - d->smoothmillis)/smoothmove;
    if(k>0)
    {
        d->o.add(vec(d->deltapos).mul(k));
        d->yaw += d->deltayaw*k;
        if(d->yaw<0) d->yaw += 360;
        else if(d->yaw>=360) d->yaw -= 360;
        d->pitch += d->deltapitch*k;
    }
}

void moveotherplayers()
{
    loopv(players) if(players[i] && players[i]->type==ENT_PLAYER)
    {
        playerent *d = players[i];
        const int lagtime = totalmillis-d->lastupdate;
        if(!lagtime || intermission || ispaused) continue;
        else if(lagtime>1000 && d->state==CS_ALIVE)
        {
            d->state = CS_LAGGED;
            continue;
        }
        if(d->state==CS_ALIVE || d->state==CS_EDITING)
        {
            if(smoothmove && d->smoothmillis>0) predictplayer(d, true);
            else moveplayer(d, 1, false);
        }
        else if(d->state==CS_DEAD && lastmillis-d->lastpain<2000) moveplayer(d, 1, true);
    }
}


bool showhudtimer(int maxsecs, int startmillis, const char *msg, bool flash)
{
    static string str = "";
    static int tickstart = 0, curticks = -1, maxticks = -1;
    int nextticks = (lastmillis - startmillis) / 200;
    if(tickstart!=startmillis || maxticks != 5*maxsecs)
    {
        tickstart = startmillis;
        maxticks = 5*maxsecs;
        curticks = -1;
        copystring(str, "\f3");
    }
    if(curticks >= maxticks) return false;
    nextticks = min(nextticks, maxticks);
    while(curticks < nextticks)
    {
        if(++curticks%5) concatstring(str, ".");
        else
        {
            defformatstring(sec)("%d", maxsecs - (curticks/5));
            concatstring(str, sec);
        }
    }
    if(nextticks < maxticks) hudeditf(HUDMSG_TIMER|HUDMSG_OVERWRITE, "%s", flash ? str : str+2);
    else hudeditf(HUDMSG_TIMER, "%s", msg);
    return true;
}

int lastspawnattempt = 0;

void showrespawntimer()
{
    if(intermission || ispaused || spawnpermission > SP_OK_NUM) return;
    if(m_arena)
    {
        if(!arenaintermission) return;
        showhudtimer(5, arenaintermission, "FIGHT!", lastspawnattempt >= arenaintermission && lastmillis < lastspawnattempt+100);
    }
    else if(player1->state==CS_DEAD && m_flags_ && (!player1->isspectating() || player1->spectatemode==SM_DEATHCAM))
    {
        int secs = 5;
        showhudtimer(secs, player1->lastdeath, "READY!", lastspawnattempt >= arenaintermission && lastmillis < lastspawnattempt+100);
    }
}

struct scriptsleep { int wait, millis; char *cmd; bool persist; };
vector<scriptsleep> sleeps;
sl_semaphore *sleepssemaphore = new sl_semaphore(1, NULL);    // guard the sleeps-vector with a semaphore, so we can add sleeps from other threads

void addsleep(int msec, const char *cmd, bool persist)
{
    sleepssemaphore->wait();
    scriptsleep &s = sleeps.add();
    s.wait = max(msec, 1);
    s.millis = lastmillis;
    s.cmd = newstring(cmd);
    s.persist = persist;
    sleepssemaphore->post();
}

void addsleep_(int *msec, char *cmd, int *persist)
{
    addsleep(*msec, cmd, *persist != 0);
}
COMMANDN(sleep, addsleep_, "isi");

void resetsleep(bool force)
{
    sleepssemaphore->wait();
    loopvrev(sleeps) if(!sleeps[i].persist || force)
    {
        DELSTRING(sleeps[i].cmd);
        sleeps.remove(i);
    }
    sleepssemaphore->post();
}

COMMANDF(resetsleeps, "", (void) { resetsleep(true); });

// let the bomb carrier know when they are standing on an active site, and drive C4 dynamic beeping
static void bombcheck()
{
    static int lastatsite = -1;
    static int lastbeepmillis = 0;

    if(!m_bomb)
    {
        lastatsite = -1;
        lastbeepmillis = 0;
        return;
    }

    if(bombinfo.state == BOMB_LIVE && bombinfo.carrier == player1->clientnum)
    {
        int atsite = -1;
        loopi(2)
        {
            if(bombinfo.sites[i].x >= 0)
            {
                float dx = player1->o.x - bombinfo.sites[i].x, dy = player1->o.y - bombinfo.sites[i].y;
                if(dx*dx + dy*dy <= 16.0f) // matches the server's competitive bomb_siteradius (4.0 units)
                {
                    atsite = i;
                    break;
                }
            }
        }
        if(atsite >= 0 && lastatsite != atsite) hudoutf("\f1You are at Site %c - press F or right-click to plant", atsite == 0 ? 'A' : 'B');
        lastatsite = atsite;
    }
    else
    {
        lastatsite = -1;
    }

    // Dynamic CS C4 audio: progressive beep tempo and pitch escalation as detonation approaches
    static bool played_10s_warning = false;
    static int lastheartbeatmillis = 0;

    if(bombinfo.state == BOMB_PLANTED || bombinfo.state == BOMB_DEFUSING)
    {
        int elapsed = lastmillis - bombinfo.updatetime;
        int remaining = max(0, bombinfo.timeremaining - elapsed);

        if(remaining > 0)
        {
            // Critical 10-second warning cue (defusal threshold without kit)
            if(remaining <= 10000 && !played_10s_warning)
            {
                hudoutf("\f3[CRITICAL] 10 SECONDS TO DETONATION!");
                audiomgr.playsound(S_RADIO_FIREINTHEHOLE, SP_HIGHEST);
                played_10s_warning = true;
            }

            int beep_interval = 1000; // default 1.0s (>30s left)
            float pitch_multiplier = 1.0f;

            if(remaining <= 1500)
            {
                beep_interval = 70; // Final 1.5s: panic climax (14 beeps/sec)
                pitch_multiplier = 1.55f;
            }
            else if(remaining <= 4000)
            {
                beep_interval = 130; // 1.5-4s left: ultra-rapid double beeps (~7.7 beeps/sec)
                pitch_multiplier = 1.40f;
            }
            else if(remaining <= 10000)
            {
                beep_interval = 220; // 4-10s left: high-urgency rapid tempo (~4.5 beeps/sec)
                pitch_multiplier = 1.25f;
            }
            else if(remaining <= 20000)
            {
                beep_interval = 480; // 10-20s left: moderate tempo (~2.1 beeps/sec)
                pitch_multiplier = 1.08f;
            }
            else if(remaining <= 30000)
            {
                beep_interval = 750; // 20-30s left: quickening (~1.3 beeps/sec)
                pitch_multiplier = 1.02f;
            }

            if(lastmillis - lastbeepmillis >= beep_interval)
            {
                location *loc = audiomgr._playsound(S_C4_BEEP, staticreference(bombinfo.pos), SP_HIGH);
                if(loc && pitch_multiplier > 1.0f) loc->pitch(pitch_multiplier);
                lastbeepmillis = lastmillis;
            }

            // Tactical heartbeat pulse for high tension in final 10s if nearby or defusing
            if(remaining <= 10000 && (player1->o.dist(bombinfo.pos) < 25.0f || bombinfo.state == BOMB_DEFUSING))
            {
                int hb_interval = (remaining <= 4000) ? 380 : 650;
                if(lastmillis - lastheartbeatmillis >= hb_interval)
                {
                    audiomgr.playsound(S_HEARTBEAT, SP_NORMAL);
                    lastheartbeatmillis = lastmillis;
                }
            }
        }
    }
    else
    {
        lastbeepmillis = 0;
        played_10s_warning = false;
        lastheartbeatmillis = 0;
    }
}

void updateworld(int curtime, int lastmillis)        // main game update loop
{
    // process command sleeps
    sleepssemaphore->wait();
    loopv(sleeps)
    {
        if(lastmillis - sleeps[i].millis >= sleeps[i].wait)
        {
            char *cmd = sleeps[i].cmd;
            sleeps[i].cmd = NULL;
            sleeps.remove(i--);
            sleepssemaphore->post();
            execute(cmd);
            delete[] cmd;
            sleepssemaphore->wait();
        }
    }
    sleepssemaphore->post();

    syncentchanges();
    physicsframe();
    checkweaponstate();
    if(getclientnum()>=0) shoot(player1, worldpos);     // only shoot when connected to server
    movebounceents();
    moveotherplayers();
    gets2c();
    showrespawntimer();
    bombcheck();
    check_freezetime();

    // Added by Rick: let bots think
    if(m_botmode || m_bomb) BotManager.Think();

    movelocalplayer();
    c2sinfo(player1);   // do this last, to reduce the effective frame lag
}

#define SECURESPAWNDIST 15
int spawncycle = -1;
int fixspawn = 2;

// returns -1 for a free place, else dist to the nearest enemy
float nearestenemy(vec place, int team)
{
    float nearestenemydist = -1;
    loopv(players)
    {
        playerent *other = players[i];
        if(!other || isteam(team, other->team)) continue;
        float dist = place.dist(other->o);
        if(dist < nearestenemydist || nearestenemydist == -1) nearestenemydist = dist;
    }
    if(nearestenemydist >= SECURESPAWNDIST || nearestenemydist < 0) return -1;
    else return nearestenemydist;
}

void gotoplayerstart(playerent *d, entity *e)
{
    d->o.x = e->x;
    d->o.y = e->y;
    d->o.z = e->z;
    d->yaw = float(e->attr1) / ENTSCALE10;
    d->pitch = 0;
    d->roll = d->movroll = d->effroll = 0;
}

vec team_spawn_base[2] = { vec(0, 0, 0), vec(0, 0, 0) };
bool team_spawn_base_init[2] = { false, false };

void init_team_spawns()
{
    loopi(2)
    {
        team_spawn_base[i] = vec(0, 0, 0);
        team_spawn_base_init[i] = false;
    }
    vector<int> team_spawns[2];
    loopv(ents)
    {
        entity &e = ents[i];
        if(e.type == PLAYERSTART)
        {
            if(e.attr2 == 0) team_spawns[0].add(i);
            else if(e.attr2 == 1) team_spawns[1].add(i);
        }
    }
    loopi(2)
    {
        if(team_spawns[i].length() > 0)
        {
            vec sum(0, 0, 0);
            loopvj(team_spawns[i]) sum.add(vec(ents[team_spawns[i][j]].x, ents[team_spawns[i][j]].y, ents[team_spawns[i][j]].z));
            sum.div((float)team_spawns[i].length());
            team_spawn_base[i] = sum;
            team_spawn_base_init[i] = true;
        }
    }
    if(!team_spawn_base_init[0] || !team_spawn_base_init[1])
    {
        vector<int> all_spawns;
        loopv(ents) if(ents[i].type == PLAYERSTART) all_spawns.add(i);
        if(all_spawns.length() >= 2)
        {
            float maxdist = -1.0f;
            int best_a = all_spawns[0], best_b = all_spawns[1];
            loopv(all_spawns)
            {
                for(int j = i + 1; j < all_spawns.length(); j++)
                {
                    vec p1(ents[all_spawns[i]].x, ents[all_spawns[i]].y, ents[all_spawns[i]].z);
                    vec p2(ents[all_spawns[j]].x, ents[all_spawns[j]].y, ents[all_spawns[j]].z);
                    float d = p1.dist(p2);
                    if(d > maxdist)
                    {
                        maxdist = d;
                        best_a = all_spawns[i];
                        best_b = all_spawns[j];
                    }
                }
            }
            team_spawn_base[0] = vec(ents[best_a].x, ents[best_a].y, ents[best_a].z);
            team_spawn_base[1] = vec(ents[best_b].x, ents[best_b].y, ents[best_b].z);
            team_spawn_base_init[0] = team_spawn_base_init[1] = true;
        }
    }
}

bool in_buy_zone(playerent *d)
{
    if(!d || d->state != CS_ALIVE) return false;
    if(editmode) return true;
    if(!m_teammode)
    {
        // In non-team modes, buyzone is anywhere near respawn point
        if(d->spawnpos.squaredlen() > 0 && d->o.dist(d->spawnpos) <= 60.0f) return true;
        return false;
    }
    int type = team_base(d->team);
    if(type != 0 && type != 1) return false;

    // Check proximity to own spawn position
    if(d->spawnpos.squaredlen() > 0 && d->o.dist(d->spawnpos) <= 80.0f) return true;

    // Check proximity to team designated base centroid
    if(!team_spawn_base_init[type]) init_team_spawns();
    if(team_spawn_base_init[type] && d->o.dist(team_spawn_base[type]) <= 90.0f) return true;

    // Check proximity to any playerstart entity of own team
    loopv(ents)
    {
        if(ents[i].type == PLAYERSTART && ents[i].attr2 == type)
        {
            if(d->o.dist(vec(ents[i].x, ents[i].y, ents[i].z)) <= 60.0f) return true;
        }
    }
    return false;
}

bool can_buy(playerent *d)
{
    if(!d || d->state != CS_ALIVE) return false;
    if(editmode) return true;
    // During freeze time, buying is always permitted in the buyzone
    if(is_freezetime()) return in_buy_zone(d);
    // 10-second buy time limit after spawn / round start
    if(lastmillis - d->lastspawn > 10000) return false;
    // Must be in designated team buy zone
    if(!in_buy_zone(d)) return false;
    return true;
}

void findplayerstart(playerent *d, bool mapcenter, int arenaspawn)
{
    entity *e = NULL;
    if(!mapcenter)
    {
        int type = team_base(d->team);
        if(!team_isactive(d->team)) type = (d == player1) ? 0 : 1;
        if(m_teammode && (type == 0 || type == 1)) {} // CS designated team spawn verification

        // Strict CS-style Team Spawns:
        // All members of Terrorists (CLA: type 0) and Counter-Terrorists (RVSF: type 1)
        // spawn strictly and exclusively at their designated team base.
        vector<int> team_spawns;
        loopv(ents)
        {
            if(ents[i].type == PLAYERSTART && ents[i].attr2 == type)
                team_spawns.add(i);
        }
        if(team_spawns.length() > 0)
        {
            if(arenaspawn >= 0)
            {
                e = &ents[team_spawns[arenaspawn % team_spawns.length()]];
            }
            else
            {
                static int team_cycle[2] = { -1, -1 };
                team_cycle[type] = (team_cycle[type] + 1) % team_spawns.length();
                e = &ents[team_spawns[team_cycle[type]]];
            }
        }
        else
        {
            // Fallback for maps without team tags: partition by designated team base
            if(!team_spawn_base_init[0] || !team_spawn_base_init[1]) init_team_spawns();
            vector<int> partitioned_spawns;
            loopv(ents)
            {
                if(ents[i].type == PLAYERSTART)
                {
                    vec spos(ents[i].x, ents[i].y, ents[i].z);
                    float d_team = spos.dist(team_spawn_base[type]);
                    float d_enemy = spos.dist(team_spawn_base[1 - type]);
                    if(d_team <= d_enemy)
                        partitioned_spawns.add(i);
                }
            }
            if(partitioned_spawns.length() > 0)
            {
                int idx = (arenaspawn >= 0) ? (arenaspawn % partitioned_spawns.length()) : rnd(partitioned_spawns.length());
                e = &ents[partitioned_spawns[idx]];
            }
            else
            {
                int s = findentity(PLAYERSTART, 0);
                if(s >= 0) e = &ents[s];
            }
        }
    }

    if(e)
    {
        gotoplayerstart(d, e);
    }
    else
    {
        d->o.x = d->o.y = (float)ssize/2;
        d->o.z = 4;
    }
    d->lastspawn = lastmillis;
    d->spawnpos = d->o;
    entinmap(d);
    exechook(HOOK_SP, "onSpawn", "%d", d->clientnum);
}

void spawnplayer(playerent *d)
{
    d->respawn();
    d->spawnstate(gamemode);
    d->state = (d==player1 && editmode) ? CS_EDITING : CS_ALIVE;
    findplayerstart(d);
}

void respawnself()
{
    if( m_mp(gamemode) ) addmsg(SV_TRYSPAWN, "r");
    else
    {
        if(team_isspect(player1->team))
        {
            addmsg(SV_SWITCHTEAM, "ri", m_teammode ? teamatoi(BotManager.GetBotTeam()) : rnd(2));
        }
        showscores(false);
        setscope(false);
        lasthit = 0;
        spawnplayer(player1);
        player1->lifesequence++;
        player1->weaponswitch(player1->primweap);
        player1->weaponchanging -= player1->weapons[player1->gunselect]->weaponchangetime/2; // 2011jan16:ft: for a little no-shoot after spawn
    }
}

void bombcarrierchanged(int oldcarrier)
{
    if(!m_bomb || bombinfo.state != BOMB_LIVE) return;
    bool attacker = team_isactive(player1->team) && team_base(player1->team) == bombinfo.attackerteam;
    if(bombinfo.carrier == player1->clientnum)
        hudoutf("\f1You have the bomb - plant at Site A or Site B");
    else if(bombinfo.carrier >= 0 && attacker)
    {
        playerent *newcarrier = getclient(bombinfo.carrier);
        if(newcarrier) hudoutf("\f3%s has the bomb", colorname(newcarrier));
    }
    else if(bombinfo.carrier < 0 && oldcarrier >= 0 && bombinfo.dropped && attacker)
        hudoutf("\f1The bomb has been dropped!");
}

VARP(freezetime, 0, 0, 15);   // default 0: rounds start immediately, no freeze
int freezetime_end = 0;
static bool was_freezetime = false;

bool is_freezetime()
{
    return freezetime_end > lastmillis;
}
COMMANDF(is_freezetime, "", () { intret(is_freezetime() ? 1 : 0); });

void check_freezetime()
{
    if(is_freezetime())
    {
        was_freezetime = true;
    }
    else if(was_freezetime)
    {
        was_freezetime = false;
        conoutf("\f2========================================");
        conoutf("\f2>>> ROUND START - GO, GO, GO! <<<");
        conoutf("\f2========================================");
        audiomgr.playsound(S_GOGETEMBOYS, SP_HIGHEST);
        audiomgr.playsound(S_ONTHEMOVE1, SP_HIGH);
    }
}

roundmvpdata current_mvp = { "", "", -1, -1, 0, 0 };
int round_planter = -1;
int round_defuser = -1;

void reset_round_stats()
{
    round_planter = -1;
    round_defuser = -1;
    if(player1) player1->round_kills = 0;
    loopv(players) if(players[i]) players[i]->round_kills = 0;
    if(freezetime > 0)
    {
        freezetime_end = lastmillis + freezetime * 1000;
        was_freezetime = true;
    }
}

void calculate_round_mvp(int winning_team)
{
    playerent *mvp = NULL;
    string reason = "";

    if(m_bomb && bombinfo.reason == BOMB_REASON_DEFUSED && round_defuser >= 0)
    {
        mvp = getclient(round_defuser);
        copystring(reason, "for defusing the bomb");
    }
    else if(m_bomb && bombinfo.reason == BOMB_REASON_EXPLODED && round_planter >= 0)
    {
        mvp = getclient(round_planter);
        copystring(reason, "for planting the bomb");
    }
    else
    {
        int max_k = 0;
        if(player1 && team_base(player1->team) == winning_team)
        {
            if(player1->round_kills > max_k)
            {
                max_k = player1->round_kills;
                mvp = player1;
            }
        }
        loopv(players)
        {
            playerent *pl = players[i];
            if(!pl || team_base(pl->team) != winning_team) continue;
            if(pl->round_kills > max_k)
            {
                max_k = pl->round_kills;
                mvp = pl;
            }
        }
        if(mvp && max_k >= 2)
        {
            formatstring(reason)("for eliminating %d enemies", max_k);
        }
        else if(mvp && max_k == 1)
        {
            copystring(reason, "for securing the decisive kill");
        }
        else
        {
            if(!mvp)
            {
                if(player1 && player1->state == CS_ALIVE && team_base(player1->team) == winning_team)
                    mvp = player1;
                else
                {
                    loopv(players) if(players[i] && players[i]->state == CS_ALIVE && team_base(players[i]->team) == winning_team)
                    {
                        mvp = players[i];
                        break;
                    }
                }
            }
            if(mvp) copystring(reason, "for surviving and securing the objective");
        }
    }

    if(mvp)
    {
        mvp->mvps++;
        copystring(current_mvp.name, colorname(mvp));
        copystring(current_mvp.reason, reason);
        current_mvp.clientnum = mvp->clientnum;
        current_mvp.team = mvp->team;
        current_mvp.displayuntil = lastmillis + 7000;
        conoutf("\f0========================================");
        conoutf("\f0★ ROUND MVP: \f1%s \f0(%s)!", current_mvp.name, current_mvp.reason);
        conoutf("\f0========================================");
        audiomgr.playsound(S_AWESOME1, SP_HIGHEST);
    }
}

void bombinfochanged(int oldstate)
{
    if(!m_bomb) return;
    switch(bombinfo.state)
    {
        case BOMB_LIVE:
            if(oldstate == BOMB_WAIT || oldstate == BOMB_END)
            {
                reset_round_stats();
                hudoutf("\f3Round %d - \f1%s attack, %s defend", bombinfo.round, team_basestring(bombinfo.attackerteam), team_basestring(team_opposite(bombinfo.attackerteam)));
            }
            break;
        case BOMB_PLANTING:
            if(bombinfo.actionactor == player1->clientnum)
            {
                if(bombinfo.site >= 0 && bombinfo.site < 2)
                    hudoutf("\f3Planting the bomb at Site %c...", bombinfo.site == 0 ? 'A' : 'B');
                else
                    hudoutf("\f3Planting the bomb...");
            }
            break;
        case BOMB_PLANTED:
            if(oldstate == BOMB_PLANTING || oldstate == BOMB_WAIT)
            {
                round_planter = bombinfo.actionactor;
                if(bombinfo.site >= 0 && bombinfo.site < 2)
                    hudoutf("\f1The bomb has been planted at Site %c!", bombinfo.site == 0 ? 'A' : 'B');
                else
                    hudoutf("\f1The bomb has been planted!");
                audiomgr.playsound(S_RADIO_BOMBPLANTED, SP_HIGHEST);
                audiomgr.playsound(S_C4_PLANT, &bombinfo.pos, SP_HIGH);
            }
            break;
        case BOMB_DEFUSING:
            if(oldstate != BOMB_DEFUSING)
            {
                round_defuser = bombinfo.actionactor;
                hudoutf(bombinfo.actionactor == player1->clientnum ? "\f3Defusing the bomb..." : "\f1The bomb is being defused!");
                audiomgr.playsound(S_FA_DEFUSING, SP_HIGHEST);
                audiomgr.playsound(S_C4_DISARM, &bombinfo.pos, SP_HIGH);
            }
            break;
        case BOMB_END:
            if(oldstate == BOMB_END) break;
            int win_team = bombinfo.result == BOMB_RESULT_ATTACKERS ? bombinfo.attackerteam : team_opposite(bombinfo.attackerteam);
            calculate_round_mvp(win_team);
            if(team_base(win_team) == TEAM_CLA) audiomgr.playsound(S_RADIO_TERWIN, SP_HIGHEST);
            else audiomgr.playsound(S_RADIO_CTWIN, SP_HIGHEST);
            if(bombinfo.reason == BOMB_REASON_EXPLODED)
            {
                particle_splash(PART_FIREBALL, 40, 1200, bombinfo.pos);
                particle_splash(PART_SMOKE, 30, 1500, bombinfo.pos);
                adddynlight(NULL, bombinfo.pos, 24, 800, 500, 255, 210, 120);
                audiomgr.playsound(S_FEXPLODE, SP_HIGHEST);
                hudoutf("\f1The bomb exploded - attackers win the round");
            }
            else if(bombinfo.reason == BOMB_REASON_DEFUSED)
            {
                audiomgr.playsound(S_RADIO_BOMBDEFUSED, SP_HIGHEST);
                hudoutf("\f3The bomb was defused - defenders win the round");
            }
            else if(bombinfo.reason == BOMB_REASON_TIME)
                hudoutf("\f3Time ran out - defenders win the round");
            else if(bombinfo.reason == BOMB_REASON_ELIMINATED)
                hudoutf(bombinfo.result == BOMB_RESULT_ATTACKERS ? "\f1Attackers win the round" : "\f3Defenders win the round");
            else
                hudoutf("\f3Round over");
            break;
    }
}

void bombaction()
{
    if(m_bomb) addmsg(SV_BOMBACTION, "r");
}
COMMAND(bombaction, "");

inline const char * spawn_message()
{
    if (spawnpermission == SP_WRONGMAP)
    {
        // Don't use "/n" within these messages. If you do, the words won't align to the middle of the screen.
        if (securemapcheck(getclientmap()))
        return "3The server will NOT allow spawning or getmap!";   // Also see client.cpp which has a conoutf message
        else return "3You must be on the correct map to spawn. Type /getmap to download it.";
    }
    else if (m_coop) return "3Type /getmap or send a map and vote for it to start co-op edit.";
    else if (multiplayer(NULL)) return "4Awaiting permission to spawn. \f2DON'T PANIC!";
    else return ""; // theres no waiting for permission in sp
    // Despite its many glaring (and occasionally fatal) inaccuracies, Dune Strike itself has outsold the
    // Encyclopedia Galactica because it is slightly cheaper, and because it has the words "Don't Panic"
    // in large, friendly letters.
}

int waiting_permission = 0;

bool tryrespawn()
{
    if(spawnpermission > SP_OK_NUM)
    {
        hudeditf(HUDMSG_TIMER, "\f%s", spawn_message());
    }
    else if(player1->state==CS_DEAD || player1->state==CS_SPECTATE)
    {
        if(team_isspect(player1->team))
        {
            respawnself();
            return true;
        }
        else
        {
            if(m_bomb)
            {
                hudeditf(HUDMSG_TIMER, "\f3waiting for the next round...");
                return false;
            }
            int respawnmillis = player1->lastdeath + (m_arena ? 0 : (m_flags_ ? 5000 : 2000));
            if(lastmillis>respawnmillis)
            {
                player1->attacking = false;
                if(m_arena)
                {
                    if(!arenaintermission) hudeditf(HUDMSG_TIMER, "waiting for new round to start...");
                    else lastspawnattempt = lastmillis;
                    return false;
                }
                if (lastmillis > waiting_permission)
                {
                    waiting_permission = lastmillis + 1000;
                    respawnself();
                }
                else hudeditf(HUDMSG_TIMER, "\f%s", spawn_message());
                return true;
            }
            else lastspawnattempt = lastmillis;
        }
    }
    return false;
}

VARP(hitsound, 0, 0, 2);

// client kill messages
void setkillmessage(const char *gun, bool gib, const char *message)
{
    int guni = getlistindex(gun, gunnames, true, -1);
    if(!valid_weapon(guni))
    {
        conoutf("invalid gun specified");
    }
    else
    {
        defformatstring(aname)("%smessage_%s", gib ? "gib" : "frag", gunnames[guni]);
        if(*message) alias(aname, message);
        const char *res = getalias(aname);
        result(res ? res : killmessages[gib ? 1 : 0][guni]);
    }
}

COMMANDF(fragmessage, "ss", (const char *gun, const char *message) { setkillmessage(gun, false, message); });
COMMANDF(gibmessage, "ss", (const char *gun, const char *message) { setkillmessage(gun, true, message); });

const char *killmessage(int gun, bool gib = false, int zone = HITZONE_NONE)
{
    if(valid_weapon(gun))
    {
        defformatstring(aname)("%smessage_%s", gib ? "gib" : "frag", gunnames[gun]);
        const char *res = getalias(aname);
        return res ? res : killmessage_for(gun, gib, zone);
    }
    return "";
}

COMMANDF(burstshots, "si", (char *gun, int *shots)
{
    int guni = getlistindex(gun, gunnames, true, -1);
    if(guni >= 0 && guns[guni].isauto)
    {
        if(*shots >= 0) burstshotssettings[guni] = min(*shots, (guns[guni].magsize-1));
        else intret(burstshotssettings[guni]);
    }
    else conoutf("invalid gun specified");
});

// damage arriving from the network, monsters, yourself, all ends up here.

void dodamage(int damage, playerent *pl, playerent *actor, int gun, bool gib, bool local, int zone)
{
    if(pl->state != CS_ALIVE || intermission || ispaused) return;
    pl->lastpain = lastmillis;
    if(zone == HITZONE_LEGS) pl->limpuntil = lastmillis + LIMPMILLIS;

    // CS Tagging: bullet or knife impact applies immediate momentum reduction and recovery slow
    if(gun != GUN_GRENADE)
    {
        float tagmult = TAG_MEDIUM;
        switch(gun)
        {
            case GUN_SNIPER:
            case GUN_ASSAULT:
            case GUN_SHOTGUN:
                tagmult = TAG_HEAVY;
                break;
            case GUN_PISTOL:
            case GUN_AKIMBO:
                tagmult = TAG_LIGHT;
                break;
            default:
                tagmult = TAG_MEDIUM;
                break;
        }

        // Apply instant velocity cut
        pl->vel.x *= tagmult;
        pl->vel.y *= tagmult;

        // Airborne tagging: stop mid-air surfing/bunny-hopping and arrest upward vertical momentum
        if(!pl->onfloor)
        {
            pl->vel.x *= 0.7f;
            pl->vel.y *= 0.7f;
            if(pl->vel.z > 0.0f) pl->vel.z = -0.1f;
        }

        // Set tagging recovery window
        pl->taguntil = lastmillis + TAGMILLIS;
        pl->tagscale = tagmult;
    }

    playerent *h = player1->isspectating() && player1->followplayercn >= 0 && (player1->spectatemode == SM_FOLLOW1ST || player1->spectatemode == SM_FOLLOW3RD || player1->spectatemode == SM_FOLLOW3RD_TRANSPARENT) ? getclient(player1->followplayercn) : NULL;
    if(!h) h = player1;
    exechook(HOOK_SP, "onHit", "%d %d %d %d %d", actor->clientnum, pl->clientnum, damage, gun, gib ? 1 : 0);

    if(actor==h && pl!=actor)
    {
        if( (hitsound == 1 || (hitsound && h != player1) ) && lasthit != lastmillis) audiomgr.playsound(S_HITSOUND, SP_HIGHEST);
        lasthit = lastmillis;
    }

    if (pl != player1)
    {
        damageeffect(damage, pl);
        audiomgr.playsound(S_PAIN1+rnd(5), pl);
    }

    if(local) damage = pl->dodamage(damage, gun, zone);
    else if(actor==player1) return;

    if(pl == h)
    {
        if(pl != actor) updatedmgindicator(pl, actor->o);
        damageblend(damage, pl);
        pl->aimpunch(damage, zone);
    }

    if(zone == HITZONE_HEAD && pl->has_helmet && pl->armour > 0)
    {
        audiomgr.playsound(S_ITEMHELMET, pl, SP_HIGH);
    }

    if(pl->health<=0) { if(local) dokill(pl, actor, gib, gun >= 0 ? gun : actor->weaponsel->type, zone); }
    else if(pl==player1) audiomgr.playsound(S_PAIN6, SP_HIGH);
    else audiomgr.playsound(S_PAIN1+rnd(5), pl);
}

void dokill(playerent *pl, playerent *act, bool gib, int gun, int zone)
{
    if(pl->state!=CS_ALIVE || intermission) return;

    exechook(HOOK_SP, "onKill", "%d %d %d %d", act->clientnum, pl->clientnum, gun, gib ? 1 : 0);

    bool headshot = (zone == HITZONE_HEAD);
    bool backstab = (gun == GUN_KNIFE && gib);
    const char *kname = (pl == act) ? "" : (act ? act->name : "");
    const char *vname = pl ? pl->name : "";
    int kteam = act ? act->team : -1;
    int vteam = pl ? pl->team : -1;
    addkillfeed(kname, kteam, vname, vteam, gun, headshot, backstab);

    const char *pname = pl == player1 ? "you" : colorname(pl);
    const char *aname = act == player1 ? "you" : colorname(act);
    const char *death = killmessage(gun, gib, zone);
    void (*outf)(const char *s, ...) = (pl == player1 || act == player1) ? hudoutf : conoutf;

    if(pl==act)
    {
        outf("\f2%s suicided%s", pname, pl==player1 ? "!" : "");
    }
    else if(isteam(pl->team, act->team))
    {
        if(pl==player1) outf("\f2you were %s by teammate %s", death, aname);
        else outf("%s%s %s teammate %s", act==player1 ? "\f3" : "\f2", aname, death, pname);
    }
    else
    {
        if(pl==player1) outf("\f2you were %s by %s", death, aname);
        else outf("\f2%s %s %s", aname, death, pname);
    }

    if(pl == act || isteam(pl->team, act->team))
    {
        if(pl != act) act->tks++;
        if(!m_mp(gamemode)) act->frags--;
    }
    else
    {
        act->round_kills++;
        if(!m_mp(gamemode)) act->frags += ( gib && gun != GUN_GRENADE && gun != GUN_SHOTGUN) ? 2 : 1;
    }

    if(pl!=act && zone == HITZONE_HEAD) audiomgr.playsound(S_HEADSHOT, SP_LOW);
    if(gib) addgib(pl);

    deathstate(pl);
    pl->deaths++;
    audiomgr.playsound(rnd(2) ? S_DIE1 : S_DIE2, pl);
}

void pstat_weap(int *cn)
{
    string weapstring = "";
    playerent *pl = getclient(*cn);
    if(pl) loopi(NUMGUNS) concatformatstring(weapstring, "%s%d %d", strlen(weapstring) ? " " : "", pl->pstatshots[i], pl->pstatdamage[i]);
    result(weapstring);
}

COMMAND(pstat_weap, "i");

VAR(minutesremaining, 1, 0, 0);
VAR(gametimecurrent, 1, 0, 0);
VAR(gametimemaximum, 1, 0, 0);
VAR(lastgametimeupdate, 1, 0, 0);

void silenttimeupdate(int milliscur, int millismax)
{
    lastgametimeupdate = lastmillis;
    gametimecurrent = milliscur;
    gametimemaximum = millismax;
    minutesremaining = (gametimemaximum - gametimecurrent + 60000 - 1) / 60000;
}

void timeupdate(int milliscur, int millismax)
{
    if (ispaused) return;
    static int lastgametimedisplay = 0;

    silenttimeupdate(milliscur, millismax);
    int lastdisplay = lastmillis - lastgametimedisplay;
    if(lastdisplay >= 0 && lastdisplay <= 1000) return; // avoid double-output
    lastgametimedisplay = lastmillis;

    if(!minutesremaining)
    {
        intermission = true;
        extern bool needsautoscreenshot;
        if(autoscreenshot) needsautoscreenshot = true;
        player1->attacking = false;
        conoutf("intermission:");
        conoutf("game has ended!");
        consolescores();
        showscores(true);
        player1->type = ENT_CAMERA; // for intermission VP - reset to ENT_PLAYER in startmap
        gotovantagepoint();
        exechook(HOOK_SP_MP, "start_intermission", "");
    }
    else
    {
        extern int gametimedisplay; // only output to console if no hud-clock with game time is being shown
        int sec = 60 - ( (gametimecurrent + ( lastmillis - lastgametimeupdate ) ) / 1000) % 60;
        if(minutesremaining==1)
        {
            audiomgr.musicsuggest(M_LASTMINUTE1 + rnd(2), 70*1000, true);
            hudoutf("%s1 minute left!", sec==60 ? "" : "less than ");
            exechook(HOOK_SP_MP, "onLastMin", "");
        }
        else if(!gametimedisplay) conoutf("time remaining: %d minutes", minutesremaining);
        else clientlogf("time remaining: %d minutes", minutesremaining);
    }
}

playerent *newclient(int cn)   // ensure valid entity
{
    if(cn<0 || cn>=MAXCLIENTS)
    {
        neterr("clientnum");
        return NULL;
    }
    while(cn>=players.length()) players.add(NULL);
    playerent *d = players[cn];
    if(d) return d;
    d = newplayerent();
    players[cn] = d;
    d->clientnum = cn;
    return d;
}

playerent *getclient(int cn)   // ensure valid entity
{
    if(cn == player1->clientnum) return player1;
    return players.inrange(cn) ? players[cn] : NULL;
}

void initclient()
{
    newname("unarmed");
    player1->team = TEAM_SPECT;
}

entity flagdummies[2] = // in case the map does not provide flags
{
    entity(-1, -1, -1, CTF_FLAG, 0, 0, 0, 0),
    entity(-1, -1, -1, CTF_FLAG, 0, 1, 0, 0)
};

void initflag(int i)
{
    flaginfo &f = flaginfos[i];
    f.flagent = &flagdummies[i];
    f.pos = vec(f.flagent->x, f.flagent->y, f.flagent->z);
    f.ack = true;
    f.actor = NULL;
    f.actor_cn = -1;
    f.team = i;
    f.state = m_ktf ? CTFF_IDLE : CTFF_INBASE;
}

void zapplayerflags(playerent *p)
{
    loopi(2) if(flaginfos[i].state==CTFF_STOLEN && flaginfos[i].actor==p) initflag(i);
}

void preparectf(bool cleanonly=false)
{
    loopi(2) initflag(i);
    if(!cleanonly)
    {
        loopv(ents)
        {
            entity &e = ents[i];
            if(e.type==CTF_FLAG)
            {
                e.spawned = true;
                if(e.attr2>=2) { conoutf("\f3invalid ctf-flag entity (%d)", i); e.attr2 = 0; }
                flaginfo &f = flaginfos[e.attr2];
                f.flagent = &e;
                f.pos.x = (float) e.x;
                f.pos.y = (float) e.y;
                f.pos.z = (float) e.z;
            }
        }
    }
}

struct gmdesc { int mode; char *desc; };
vector<gmdesc> gmdescs;

void gamemodedesc(int *modenr, char *desc)
{
    if(!desc) return;
    struct gmdesc &gd = gmdescs.add();
    gd.mode = *modenr;
    gd.desc = newstring(desc);
}

COMMAND(gamemodedesc, "is");

void resetmap(bool mrproper)
{
    resetsleep();
    resetzones();
    clearminimap();
    cleardynlights();
    reseteditor();
    changedents.setsize(0);
    deleted_ents.setsize(0);
    particlereset();
    setmapinfo("", "");
    if(mrproper)
    {
        audiomgr.clearworldsounds();
        setvar("gamespeed", 100);
        setvar("paused", 0);
        setvar("fog", DEFAULT_FOG);
        setvar("fogcolour", DEFAULT_FOGCOLOUR);
        setvar("shadowyaw", DEFAULT_SHADOWYAW);
    }
}

int suicided = -1;

VARP(showmodedescriptions, 0, 1, 1);

void startmap(const char *name, bool reset, bool norespawn)   // called just after a map load
{
    player1->type = ENT_PLAYER; // intermission VP requires ENT_CAMERA
    extern bool canceldownloads;
    canceldownloads = false;
    copystring(clientmap, name);

    if(m_bomb) bombinfo.reset();

    if(norespawn) return;

    sendmapidenttoserver = true;
    if(m_botmode || m_bomb) BotManager.BeginMap(name);
    else kickallbots();
    showmipstats = false;
    clearbounceents();
    preparectf(!(m_flags_ || m_bomb));
    suicided = -1;
    spawncycle = -1;
    init_team_spawns();
    lasthit = 0;
    if(m_valid(gamemode) && !m_mp(gamemode)) respawnself();
    else findplayerstart(player1);
	editingsettingsshowminimal = true; // 1st edittoggle shows edithideentmask(!=0); turned off health pickups last session 2 months ago? now you remember!

    if(!reset) return;

    player1->startmap();
    loopv(players) if(players[i]) players[i]->startmap();
    if(editmode) toggleedit(true);
    intermission = false;
    showscores(false);
    closemenu("Download demo");    // close and reset demo list, because it may be no longer accurate, since a new game has started
    extern void *downloaddemomenu;
    menureset(downloaddemomenu);
    needscoresreorder = true;
    minutesremaining = -1;
    lastgametimeupdate = 0;
    arenaintermission = 0;
    ispaused = 0;
    bool noflags = (m_ctf || m_ktf) && !clentstats.hasflags;
    if(*clientmap) conoutf("game mode is \"%s\"%s", modestr(gamemode, modeacronyms > 0), noflags ? " - \f2but there are no flag bases on this map" : "");

    if(showmodedescriptions && (multiplayer(NULL) || m_botmode))
    {
        loopv(gmdescs) if(gmdescs[i].mode == gamemode) conoutf("\f1%s", gmdescs[i].desc);
    }

    // execute mapstart event once
    const char *mapstartonce = getalias("mapstartonce");
    if(mapstartonce && mapstartonce[0])
    {
        addsleep(0, mapstartonce); // do this as a sleep to make sure map changes don't recurse inside a welcome packet
        // BTW: in v1.0.4 sleep 1 was required to make it work on initial mapload [flowtron:2010jun25]
        alias("mapstartonce", "");
    }
    // execute mapstart event
    const char *mapstartalways = getalias("mapstartalways");
    if(mapstartalways && mapstartalways[0])
    {
        addsleep(0, mapstartalways);
    }
}

void suicide()
{
    if(player1->state == CS_ALIVE && suicided!=player1->lifesequence && !ispaused)
    {
        addmsg(SV_SUICIDE, "r");
        suicided = player1->lifesequence;
    }
}

COMMAND(suicide, "");

// console and audio feedback

void flagmsg(int flag, int message, int actor, int flagtime)
{
    static int musicplaying = -1;
    playerent *act = getclient(actor);
    if(actor != getclientnum() && !act && message != FM_RESET) return;
    bool own = flag == team_base(player1->team);
    bool neutral = team_isspect(player1->team);
    bool firstperson = actor == getclientnum();
    bool teammate = !act ? true : isteam(player1->team, act->team);
    bool firstpersondrop = false;
    defformatstring(ownerstr)("the %s", teamnames[flag]);
    const char *teamstr = m_ktf ? "the" : neutral ? ownerstr : own ? "your" : "the enemy";
    const char *flagteam = (m_ktf && !neutral) ? (teammate ? "your teammate " : "your enemy ") : "";

    exechook(HOOK_SP, "onFlag", "%d %d %d", message, actor, flag);

    switch(message)
    {
        case FM_PICKUP:
            audiomgr.playsound(S_FLAGPICKUP, SP_HIGHEST);
            if(firstperson)
            {
                hudoutf("\f2you have the %sflag", m_ctf ? "enemy " : "");
                audiomgr.musicsuggest(M_FLAGGRAB, m_ctf ? 90*1000 : 900*1000, true);
                musicplaying = flag;
            }
            else hudoutf("\f2%s%s has %s flag", flagteam, colorname(act), teamstr);
            break;

        case FM_LOST:
        case FM_DROP:
        {
            const char *droplost = message == FM_LOST ? "lost" : "dropped";
            audiomgr.playsound(S_FLAGDROP, SP_HIGHEST);
            if(firstperson)
            {
                hudoutf("\f2you %s the flag", droplost);
                firstpersondrop = true;
            }
            else hudoutf("\f2%s %s %s flag", colorname(act), droplost, teamstr);
            break;
        }
        case FM_RETURN:
            audiomgr.playsound(S_FLAGRETURN, SP_HIGHEST);
            if(firstperson) hudoutf("\f2you returned your flag");
            else hudoutf("\f2%s returned %s flag", colorname(act), teamstr);
            break;

        case FM_SCORE:
            audiomgr.playsound(S_FLAGSCORE, SP_HIGHEST);
            if(firstperson)
            {
                hudoutf("\f2you scored");
                if(m_ctf) firstpersondrop = true;
            }
            else hudoutf("\f2%s scored for %s", colorname(act), neutral ? teamnames[act->team] : teammate ? "your team" : "the enemy team");
            break;

        case FM_KTFSCORE:
        {
            audiomgr.playsound(S_KTFSCORE, SP_HIGHEST);
            const char *ta = firstperson ? "you have" : colorname(act);
            const char *tb = firstperson ? "" : " has";
            const char *tc = firstperson ? "" : flagteam;
            int m = flagtime / 60;
            if(m)
                hudoutf("\f2%s%s%s kept the flag for %d min %d s now", tc, ta, tb, m, flagtime % 60);
            else
                hudoutf("\f2%s%s%s kept the flag for %d s now", tc, ta, tb, flagtime);
            break;
        }
        case FM_SCOREFAIL: // sound?
            hudoutf("\f2%s failed to score (own team flag not taken)", firstperson ? "you" : colorname(act));
            break;

        case FM_RESET:
            audiomgr.playsound(S_FLAGRETURN, SP_HIGHEST);
            hudoutf("the server reset the flag");
            firstpersondrop = true;
            break;
    }
    if(firstpersondrop && flag == musicplaying)
    {
        audiomgr.musicfadeout(M_FLAGGRAB);
        musicplaying = -1;
    }
}

void dropflag() { tryflagdrop(true); }
COMMAND(dropflag, "");

char *votestring(int type, const char *arg1, const char *arg2, const char *arg3)
{
    const char *msgs[] = { "kick player %s, reason: %s", "ban player %s, reason: %s", "remove all bans", "set mastermode to %s", "%s autoteam", "force player %s to team %s", "give admin to player %s", "load map %s in mode %s%s%s", "%s demo recording for the next match", "stop demo recording", "clear all demos", "set server description to '%s'", "shuffle teams", "%s the game" };
    const char *msg = msgs[type];
    char *out = newstring(MAXSTRLEN);
    out[MAXSTRLEN] = '\0';
    switch(type)
    {
        case SA_KICK:
        case SA_BAN:
        case SA_FORCETEAM:
        case SA_GIVEADMIN:
        {
            int cn = atoi(arg1);
            playerent *p = getclient(cn);
            if(!p) break;
            if (type == SA_KICK || type == SA_BAN)
            {
                string reason = "";
                if(m_teammode) formatstring(reason)("%s (%d tk%s, ping %d)", arg2, p->tks, p->tks == 1 ? "" : "s", p->ping);
                else formatstring(reason)("%s (ping %d)", arg2, p->ping);
                formatstring(out)(msg, colorname(p), reason);
            }
            else if(type == SA_FORCETEAM)
            {
                int team = atoi(arg2);
                formatstring(out)(msg, colorname(p), team_isvalid(team) ? teamnames[team] : "");
            }
            else formatstring(out)(msg, colorname(p));
            break;
        }
        case SA_MASTERMODE:
            formatstring(out)(msg, mmfullname(atoi(arg1)));
            break;
        case SA_AUTOTEAM:
        case SA_RECORDDEMO:
            formatstring(out)(msg, atoi(arg1) == 0 ? "disable" : "enable");
            break;
        case SA_MAP:
        {
            int n = atoi(arg2);
            string timestr = "";
            if(arg3 && arg3[0])
            {
                int time = atoi(arg3);
                if(time > 0 && time != defaultgamelimit(n)) formatstring(timestr)(" for %d minute%s", time, time == 1 ? "" : "s");
            }

            if ( n >= GMODE_NUM )
            {
                formatstring(out)(msg, arg1, modestr(n-GMODE_NUM, modeacronyms > 0)," (in the next game)", timestr);
            }
            else
            {
                formatstring(out)(msg, arg1, modestr(n, modeacronyms > 0), "", timestr);
            }
            break;
        }
        case SA_SERVERDESC:
            formatstring(out)(msg, arg1);
            break;
        case SA_PAUSE:
            formatstring(out)(msg, atoi(arg1) == 1 ? "pause" : "resume");
            break;
        default:
            formatstring(out)(msg, arg1, arg2);
            break;
    }
    return out;
}

votedisplayinfo *newvotedisplayinfo(playerent *owner, int type, const char *arg1, const char *arg2, const char *arg3)
{
    if(type < 0 || type >= SA_NUM) return NULL;
    votedisplayinfo *v = new votedisplayinfo();
    v->owner = owner;
    v->type = type;
    v->millis = totalmillis + (30+10)*1000;
    char *votedesc = votestring(type, arg1, arg2, arg3);
    copystring(v->desc, votedesc);
    DELETEA(votedesc);
    return v;
}

votedisplayinfo *curvote = NULL, *calledvote = NULL;

void callvote(int type, const char *arg1, const char *arg2, const char *arg3)
{
    if(calledvote) return;
    votedisplayinfo *v = newvotedisplayinfo(player1, type, arg1, arg2, arg3);
    if(v)
    {
        calledvote = v;
        packetbuf p(MAXTRANS, ENET_PACKET_FLAG_RELIABLE);
        putint(p, SV_CALLVOTE);
        putint(p, v->type);
        switch(v->type)
        {
            case SA_KICK:
            case SA_BAN:
                putint(p, atoi(arg1));
                sendstring(arg2, p);
                break;
            case SA_MAP:
                sendstring(arg1, p);
                putint(p, atoi(arg2));
                putint(p, atoi(arg3));
                break;
            case SA_SERVERDESC:
                sendstring(arg1, p);
                break;
            case SA_STOPDEMO:
                // compatibility
                break;
            case SA_REMBANS:
            case SA_SHUFFLETEAMS:
                break;
            case SA_FORCETEAM:
                putint(p, atoi(arg1));
                putint(p, atoi(arg2));
                break;
            case SA_PAUSE:
                putint(p, atoi(arg1));
                break;
            default:
                putint(p, atoi(arg1));
                break;
        }
        sendpackettoserv(1, p.finalize());
        exechook(HOOK_SP_MP, "onCallVote", "%d %d [%s] [%s]", type, player1->clientnum, arg1, arg2);
    }
    else conoutf("\f3invalid vote");
}

void scallvote(int *type, const char *arg1, const char *arg2)
{
    if(type && inmainloop)
    {
        int t = *type;
        switch (t)
        {
            case SA_MAP:
            {
                //FIXME: this stupid conversion of ints to strings and back should
                //  really be replaced with a saner method
                defformatstring(m)("%d", nextmode);
                callvote(t, arg1, m, arg2);
                break;
            }
            case SA_PAUSE:
            {
                if (!arg1 || !isdigit(arg1[0]) || !multiplayer(NULL))
                {
                    if(!multiplayer(NULL))
                        conoutf("\f3pause is not available in singleplayer.");
                    else if (arg1 && !isdigit(arg1[0])) conoutf("\f3invalid vote");
                    break;
                }
                callvote(t, arg1, arg2);
                break;
            }
            case SA_KICK:
            case SA_BAN:
            {
                if (!arg1 || !isdigit(arg1[0]) || !arg2 || strlen(arg2) <= 3 || !multiplayer(NULL))
                {
                    if(!multiplayer(NULL))
                        conoutf("\f3%s is not available in singleplayer.", t == SA_BAN ? "Ban" : "Kick");
                    else if(arg1 && !isdigit(arg1[0])) conoutf("\f3invalid vote");
                    else conoutf("\f3invalid reason");
                    break;
                }
            }
            case SA_FORCETEAM:
            {
                int team = atoi(arg2);
                if(team < 0) arg2 = (team == 0) ? "CT" : "Terrorists";
                // fall through
            }
            default:
                callvote(t, arg1, arg2);
        }
    }
}

int vote(int v)
{
    if(!curvote || v < 0 || v >= VOTE_NUM) return 0;
    if(curvote->localplayervoted) { conoutf("\f3you voted already"); return 0; }
    packetbuf p(MAXTRANS, ENET_PACKET_FLAG_RELIABLE);
    putint(p, SV_VOTE);
    putint(p, v);
    sendpackettoserv(1, p.finalize());
    if(!curvote) return 0;
    curvote->stats[v]++;
    curvote->localplayervoted = true;
    return 1;
}

VAR(votepending, 1, 0, 0);

void displayvote(votedisplayinfo *v)
{
    if(!v) return;
    DELETEP(curvote);
    curvote = v;
    conoutf("%s called a vote: %s", v->owner ? colorname(v->owner) : "", curvote->desc);
    audiomgr.playsound(S_CALLVOTE, SP_HIGHEST);
    curvote->localplayervoted = false;
    votepending = 1;
}

void callvotesuc()
{
    if(!calledvote) return;
    displayvote(calledvote);
    calledvote = NULL;
    vote(VOTE_YES); // not automatically done by callvote to keep a clear sequence
}

void callvoteerr(int e)
{
    if(e < 0 || e >= VOTEE_NUM) return;
    conoutf("\f3could not vote: %s", voteerrorstr(e));
    DELETEP(calledvote);
}

void votecount(int v) { if(curvote && v >= 0 && v < VOTE_NUM) curvote->stats[v]++; }
void voteresult(int v)
{
    if(curvote && v >= 0 && v < VOTE_NUM)
    {
        curvote->result = v;
        curvote->millis = totalmillis + 5000;
        conoutf("vote %s", v == VOTE_YES ? "passed" : "failed");
        if(multiplayer(NULL)) audiomgr.playsound(v == VOTE_YES ? S_VOTEPASS : S_VOTEFAIL, SP_HIGH);
        exechook(HOOK_SP_MP, "onVoteEnd", "");
        votepending = 0;
    }
}

void clearvote() { DELETEP(curvote); DELETEP(calledvote); }

const char *modestrings[] =
{
    "tdm", "coop", "dm", "lms", "ts", "ctf", "pf", "btdm", "bdm", "lss",
    "osok", "tosok", "bosok", "htf", "tktf", "ktf", "tpf", "tlss", "bpf", "blss", "btsurv", "btosok", "bomb", "ktfc"
};

void setnext(char *mode, char *map)
{
    if(!multiplayer(NULL)) { //RR 10/12/12 - Is this the action we want?
        conoutf("You cannot use setnext in singleplayer.");
        return;
    }
    if(!mode || !map) return;
    loopi(GMODE_NUM)
    {
        switch(i)
        {
            case GMODE_COOPEDIT:
            case GMODE_BOTTEAMDEATHMATCH:
            case GMODE_BOTDEATHMATCH:
            case GMODE_BOTONESHOTONEKILL:
            case GMODE_BOTLSS:
            case GMODE_BOTPISTOLFRENZY:
            case GMODE_BOTTEAMONESHOTONKILL:
                continue;
        }
        if(!strcmp(mode, modestrings[i]))
        {
            nextmode=i+GMODE_NUM;
            string nm = ""; itoa(nm, nextmode);
            callvote(SA_MAP, map, nm, "0");
            break;
        }
    }
}
COMMAND(setnext, "ss");

void gonext(int *arg1)
{
    if(calledvote || !multiplayer(NULL)) return;
    packetbuf p(MAXTRANS, ENET_PACKET_FLAG_RELIABLE);
    putint(p, SV_CALLVOTE);
    putint(p, SA_MAP);
    sendstring("+1", p);
    putint(p, *arg1);
    putint(p, -1);
    sendpackettoserv(1, p.finalize());
}
COMMAND(gonext, "i");

COMMANDN(callvote, scallvote, "iss"); //fixme,ah
COMMANDF(vote, "i", (int *v) { vote(*v); });

void cmd_pause(int* arg1)
{
    if(*arg1 != 0 && *arg1 != 1) return;
    if(servstate.mastermode != MM_MATCH && servstate.mastermode != MM_PRIVATE)
    {
        conoutf("You may only pause the game in mastermode private or match.");
        return;
    }
    defformatstring(m)("%d", *arg1);
    callvote(SA_PAUSE, m, "-1", "0");
}
COMMANDN(pause, cmd_pause, "i");

void cleanplayervotes(playerent *p)
{
    if(calledvote && calledvote->owner==p) calledvote->owner = NULL;
    if(curvote && curvote->owner==p) curvote->owner = NULL;
}

void whois(int *cn)
{
    string tmp;
    loopv(players) if(players[i] && players[i]->type == ENT_PLAYER && (*cn == -1 || players[i]->clientnum == *cn))
    {
        playerent *p = players[i];
        conoutf("WHOIS client %d:\tname %s , IP %s , %d teamkill%s", p->clientnum, colorname(p), iptoa(p->address, tmp), p->tks, p->tks == 1 ? "" : "s"); // full IP
    }
}
COMMAND(whois, "i");

void getvita(int *cn)
{
    addmsg(SV_GETVITA, "ri", *cn);
}
COMMAND(getvita, "i");


void findcn(char *name)
{
    loopv(players) if(players[i] && !strcmp(name, players[i]->name))
    {
        intret(players[i]->clientnum);
        return;
    }
    if(!strcmp(name, player1->name)) { intret(player1->clientnum); return; }
    intret(-1);
}
COMMAND(findcn, "s");

int sessionid = 0;

void setadmin(int *claim, char *password)
{
    if(!*claim && (player1->clientrole))
    {
        conoutf("you released admin status");
        addmsg(SV_SETADMIN, "ri", 0);
    }
    else if(*claim != 0 && *password)
        addmsg(SV_SETADMIN, "ris", *claim, genpwdhash(player1->name, password, sessionid));
    else if(*claim != 0)
        addmsg(SV_SETADMIN, "ri", *claim);
}
COMMAND(setadmin, "is");

static vector<mline> mlines;

void *kickmenu = NULL, *banmenu = NULL, *forceteammenu = NULL, *giveadminmenu = NULL;

void refreshsopmenu(void *menu, bool init)
{
    menureset(menu);
    mlines.shrink(0);
    mlines.reserve(players.length());
    loopv(players) if(players[i])
    {
        mline &m = mlines.add();
        copystring(m.name, colorname(players[i]));
        string kbr;
        if(getalias("_kickbanreason")!=NULL) formatstring(kbr)(" [ %s ]", getalias("_kickbanreason")); // leading space!
        formatstring(m.cmd)("%s %d%s", menu==kickmenu ? "kick" : (menu==banmenu ? "ban" : (menu==forceteammenu ? "forceteam" : "giveadmin")), i, (menu==kickmenu||menu==banmenu)?(strlen(kbr)>8?kbr:" NONE"):""); // 8==3 + "format-extra-chars"
        menuitemmanual(menu, m.name, m.cmd);
    }
}

extern bool watchingdemo;
VARP(spectatepersistent,0,1,1);

// rotate through all spec-able players
playerent *updatefollowplayer(int shiftdirection)
{
    playerent *f = players.inrange(player1->followplayercn) ? players[player1->followplayercn] : NULL; // last spectated player

    // collect spec-able players
    int omit_team = m_teammode && !watchingdemo && player1->team != TEAM_SPECT ? team_opposite(team_base(player1->team)) : TEAM_NUM; // don't spect enemy team in team mode
    bool stayondeadplayers = spectatepersistent || !m_arena;
    vector<playerent *> available;
    loopv(players) if(players[i])
    {
        if(team_group(players[i]->team) == omit_team) continue; // if not team SPECT and not watchingdemo and teammode: don't spectate enemy team
        if((players[i]->state == CS_DEAD || players[i]->isspectating()) && (!stayondeadplayers || players[i] != f)) continue; // don't spect dead players, but in some cases stay on them
        available.add(players[i]);
    }
    if(available.length() < 1) return NULL;

    // rotate
    int oldidx = f ? available.find(f) : 0;
    if(oldidx < 0) oldidx = 0;
    int idx = ((oldidx + shiftdirection) % available.length() + available.length()) % available.length();

    if(player1->followplayercn != available[idx]->clientnum) addmsg(SV_SPECTCN, "ri", available[idx]->clientnum);
    player1->followplayercn = available[idx]->clientnum;
    return players[player1->followplayercn];
}

void spectate()
{
    if(m_demo || editmode) return;
    if(!team_isspect(player1->team)) addmsg(SV_SWITCHTEAM, "ri", TEAM_SPECT);
    else tryrespawn();
}
COMMAND(spectate, "");

void setfollowplayer(int cn)
{
    // silently ignores invalid player-cn value passed
    if(players.inrange(cn) && players[cn] && !m_botmode)
    {
        if(!(m_teammode && player1->team != TEAM_SPECT && !watchingdemo && team_base(players[cn]->team) != team_base(player1->team)))
        {
            if(player1->followplayercn != cn) addmsg(SV_SPECTCN, "ri", (player1->followplayercn = cn));
            if(player1->spectatemode == SM_FLY) player1->spectatemode = SM_FOLLOW1ST;
        }
    }
}
COMMANDF(setfollowplayer, "i", (int *cn) { setfollowplayer(*cn); });

// SM_OVERVIEW shows all players and their activity - could be used unfairly, possible TODO: allow restricting access by server config and votes
bool smoverviewflyforbidden()
{
    return (player1->team != TEAM_SPECT && !watchingdemo);
}

// set new spect mode
void spectatemode(int mode)
{
    if((player1->state != CS_DEAD && player1->state != CS_SPECTATE && !team_isspect(player1->team)) || (!m_teammode && !team_isspect(player1->team) && servstate.mastermode == MM_MATCH)) return;  // during ffa matches only SPECTATORS can spectate
    if(mode == player1->spectatemode) return;
    if((mode == SM_OVERVIEW || mode == SM_FLY) && smoverviewflyforbidden()) return;
    showscores(false);
    switch(mode)
    {
        case SM_DEATHCAM:
        case SM_FOLLOW1ST:
        case SM_FOLLOW3RD:
        case SM_FOLLOW3RD_TRANSPARENT:
        {
            if(players.length() && updatefollowplayer()) break;
            else if (smoverviewflyforbidden()) mode = SM_DEATHCAM;
            else mode = SM_FLY;
        }
        case SM_FLY:
        {
            if(player1->spectatemode != SM_FLY)
            {
                playerent *f = getclient(player1->followplayercn);
                if(f)
                {
                    player1->o = f->o;
                    player1->yaw = f->yaw;
                    player1->pitch = 0.0f;
                    player1->resetinterp();
                    physent d = *player1;
                    d.radius = d.eyeheight = d.maxeyeheight = d.aboveeye = 0.1;
                    if(collide(&d, false)) // need air around
                    {
                        int x = findentity(PLAYERSTART,rnd(ents.length()));
                        if(x>=0)
                        {
                            gotoplayerstart(player1, &ents[x]);
                            player1->o.z = S((int)player1->o.x, (int)player1->o.y)->floor + player1->maxeyeheight;
                            entinmap(player1);
                        }
                        else
                        {
                            spectatemode(SM_OVERVIEW); // fail-safe
                        }
                    }
                }
                else entinmap(player1); // or drop 'em at a random place
                addmsg(SV_SPECTCN, "ri", (player1->followplayercn = FPCN_FLY));
            }
            break;
        }
        case SM_OVERVIEW:
            addmsg(SV_SPECTCN, "ri", (player1->followplayercn = FPCN_OVERVIEW));
            break;
        default: break;
    }
    player1->spectatemode = mode;
}
COMMANDF(spectatemode, "i", (int *mode) { spectatemode(*mode); });

void togglespect() // cycle through all spectating modes
{
    int mode;
    if(player1->spectatemode==SM_NONE) mode = SM_FOLLOW1ST; // start with 1st person spect
    else mode = SM_FOLLOW1ST + ((player1->spectatemode - SM_FOLLOW1ST + 1) % ((smoverviewflyforbidden() ? SM_FLY : SM_NUM/*SM_OVERVIEW*/)-SM_FOLLOW1ST)); // replace SM_OVERVIEW by SM_NUM to enable overview mode
    spectatemode(mode);
}
COMMAND(togglespect, "");

void changefollowplayer(int *shift)
{
    updatefollowplayer(*shift);
}
COMMAND(changefollowplayer, "i");

void spectatecn()
{
    int spectcn = -1;
    if(player1->isspectating() && player1->spectatemode >= SM_FOLLOW1ST && player1->spectatemode <= SM_FOLLOW3RD_TRANSPARENT)
        spectcn = player1->followplayercn;
    intret(spectcn);
}
COMMAND(spectatecn, "");

void serverextension(char *ext, char *args)
{
    if(!ext || !ext[0]) return;
    size_t n = args ? strlen(args)+1 : 0;
    if(n>0) addmsg(SV_EXTENSION, "rsis", ext, n, args);
    else addmsg(SV_EXTENSION, "rsi", ext, n);
}
COMMAND(serverextension, "ss");

// ---- temporary hit zone self test (removed after verification) ----
static const char *hitzonetestname(int zone)
{
    switch(zone)
    {
        case HITZONE_TORSO: return "TORSO";
        case HITZONE_HEAD: return "HEAD";
        case HITZONE_STOMACH: return "STOMACH";
        case HITZONE_LEGS: return "LEGS";
        case HITZONE_ARMS: return "ARMS";
        default: return "NONE";
    }
}

static void hitzoneselftestfn()
{
    int failures = 0;

    playerent *d = player1;
    vec so(d->o), shead(d->head);
    float syaw = d->yaw, spitch = d->pitch, seye = d->eyeheight, srad = d->radius;
    d->o = vec(0, 0, 0);
    d->head = vec(0, 0, 0.293f);
    d->yaw = d->pitch = 0;
    d->eyeheight = 4.5f;
    d->radius = 1.1f;

    static const struct { const char *name; float fx, fy, fz, tx, ty, tz; int want; } checks[] =
    {
        { "front head",        0, -20, 0.55f,  0, 20, 0.55f,  HITZONE_HEAD },
        { "front chest",       0, -20, -0.5f,  0, 20, -0.5f,  HITZONE_TORSO },
        { "front stomach",     0, -20, -2.0f,  0, 20, -2.0f,  HITZONE_STOMACH },
        { "front legs",        0, -20, -3.5f,  0, 20, -3.5f,  HITZONE_LEGS },
        { "front feet",        0, -20, -4.4f,  0, 20, -4.4f,  HITZONE_LEGS },
        { "over head",         0, -20, 1.5f,   0, 20, 1.5f,   HITZONE_NONE },
        { "wide miss",         1.5f, -20, -0.5f, 1.5f, 20, -0.5f, HITZONE_NONE },
        { "chest edge",        0.9f, -20, -0.5f, 0.9f, 20, -0.5f, HITZONE_ARMS },
        { "side chest",        -20, 0, -0.5f,  20, 0, -0.5f,  HITZONE_ARMS },
        { "back chest",        0, 20, -0.5f,   0, -20, -0.5f, HITZONE_TORSO },
        { "legs edge",         0.9f, -20, -3.5f, 0.9f, 20, -3.5f, HITZONE_LEGS }
    };
    loopi((int)(sizeof(checks)/sizeof(checks[0])))
    {
        vec end;
        int got = intersect(d, vec(checks[i].fx, checks[i].fy, checks[i].fz), vec(checks[i].tx, checks[i].ty, checks[i].tz), &end);
        if(got != checks[i].want) { failures++; conoutf("hitzone FAIL %s: got %s want %s", checks[i].name, hitzonetestname(got), hitzonetestname(checks[i].want)); }
    }

    // crouching shrinks the hitbox with the eye height
    d->eyeheight = 2.5f;
    if(intersect(d, vec(0, -20, -2.0f), vec(0, 20, -2.0f)) != HITZONE_LEGS) { failures++; conoutf("hitzone FAIL crouch legs"); }
    if(intersect(d, vec(0, -20, -0.5f), vec(0, 20, -0.5f)) != HITZONE_TORSO) { failures++; conoutf("hitzone FAIL crouch torso"); }
    if(intersect(d, vec(0, -20, 0.55f), vec(0, 20, 0.55f)) != HITZONE_HEAD) { failures++; conoutf("hitzone FAIL crouch head"); }
    d->eyeheight = 4.5f;

    // yawing the player rotates the arms with the body
    d->yaw = 90;
    if(intersect(d, vec(-20, 0, -0.5f), vec(20, 0, -0.5f)) != HITZONE_TORSO) { failures++; conoutf("hitzone FAIL yaw torso"); }
    if(intersect(d, vec(-20, 0.9f, -0.5f), vec(20, 0.9f, -0.5f)) != HITZONE_ARMS) { failures++; conoutf("hitzone FAIL yaw arms"); }
    d->yaw = 0;

    d->o = so; d->head = shead; d->yaw = syaw; d->pitch = spitch; d->eyeheight = seye; d->radius = srad;

    // multipliers: Head (4.0x), Stomach (1.25x), Torso (1.0x), Legs (0.75x), Arms (0.75x)
    if(hitzonescale(HITZONE_HEAD) != 4.0f || hitzonescale(HITZONE_STOMACH) != 1.25f || hitzonescale(HITZONE_LEGS) != 0.75f
       || hitzonescale(HITZONE_ARMS) != 0.75f || hitzonescale(HITZONE_TORSO) != 1.0f) { failures++; conoutf("hitzone FAIL scale"); }

    // armour applies to head and body via piercing calculation:
    // Carbine has 70% piercing. For damage = 60:
    // health_dmg = ceil(60 * 0.70) = 42.
    // armor_absorb = 60 - 42 = 18.
    // armor_dmg = ceil(18 * 0.5) = 9.
    playerstate ps;
    ps.health = 100; ps.armour = 100; ps.has_helmet = true;
    int dmg = ps.dodamage(60, GUN_CARBINE, HITZONE_HEAD);
    if(dmg != 42 || ps.health != 58 || ps.armour != 91) { failures++; conoutf("hitzone FAIL head armour: dmg %d health %d armour %d", dmg, ps.health, ps.armour); }
    // Unarmored headshot without helmet takes full 60 damage directly to health:
    playerstate ps_no_helm;
    ps_no_helm.health = 100; ps_no_helm.armour = 100; ps_no_helm.has_helmet = false;
    int dmg_no_helm = ps_no_helm.dodamage(60, GUN_CARBINE, HITZONE_HEAD);
    if(dmg_no_helm != 60 || ps_no_helm.health != 40 || ps_no_helm.armour != 100) { failures++; conoutf("hitzone FAIL head no-helmet: dmg %d", dmg_no_helm); }
    ps.health = 100; ps.armour = 100; ps.has_helmet = true;
    dmg = ps.dodamage(60, GUN_CARBINE, HITZONE_TORSO);
    if(dmg != 42 || ps.health != 58 || ps.armour != 91) { failures++; conoutf("hitzone FAIL torso armour: dmg %d health %d armour %d", dmg, ps.health, ps.armour); }
    ps.health = 100; ps.armour = 100; ps.has_helmet = true;
    dmg = ps.dodamage(INT_MAX, GUN_KNIFE, HITZONE_TORSO);
    if(dmg != 100 || ps.health != 0 || ps.armour != 0) { failures++; conoutf("hitzone FAIL suicide"); }

    // kill feed wording
    if(strcmp(killmessage_for(GUN_PISTOL, false, HITZONE_HEAD), "headshot")) { failures++; conoutf("hitzone FAIL headshot message"); }
    if(strcmp(killmessage_for(GUN_PISTOL, false, HITZONE_TORSO), "busted")) { failures++; conoutf("hitzone FAIL torso message"); }
    if(strcmp(killmessage_for(GUN_KNIFE, true, HITZONE_LEGS), "slashed")) { failures++; conoutf("hitzone FAIL knife message"); }

    // shotgun info round trip
    loopi(7) loopj(SGDMGBONUS+1) loopk(NUMHITZONES)
    {
        int info = hitinfopack(j, k, i, i*3 % (SGRAYS+1), i*5 % (SGRAYS+1));
        int bd, zn, c, m, o;
        hitinfounpack(info, bd, zn, c, m, o);
        if(bd != j || zn != k || c != i || m != i*3 % (SGRAYS+1) || o != i*5 % (SGRAYS+1))
        {
            failures++;
            conoutf("hitzone FAIL pack %d %d %d", i, j, k);
            break;
        }
    }

    conoutf("hitzoneselftest done: %d failure%s", failures, failures == 1 ? "" : "s");
}
COMMANDN(hitzoneselftest, hitzoneselftestfn, "");

