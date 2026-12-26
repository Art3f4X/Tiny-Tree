// Tree battle: the rules, and how two sticks keep the same fight. No screen in here.
// Both sticks work out every round by themselves from the same numbers, so only the moves travel through the air.
#pragma once
#include "radio.h"
#define DUEL_MAGIC 0x31425454   // "TTB1"
enum Move : uint8_t { M_NONE, M_LEAF, M_BARK, M_SPECIAL };
struct Choice { uint8_t move, power; };                 // power 0..100 comes from the gyroscope
struct __attribute__((packed)) DuelMsg {
  uint32_t magic; uint8_t from[6], to[6]; uint32_t nonce, peer; uint8_t fighting, round; Choice now, before; uint8_t roots10; Packet tree;
};
static_assert(sizeof(DuelMsg) <= 250, "too big for one radio message");
static const char* SPECIAL[6] = {"Old roots", "Fire leaves", "Acorn bombs", "Needle rain", "Whip", "Blossom sip"};
static const char* SPECIAL_WHAT[6] = {"also heals you", "keeps burning", "hits hardest", "goes through bark", "drains their charge", "drinks their health"};

struct Fighter { uint8_t sp; int hp, left, maxhp, dmg, armor, charge, burn; uint32_t nonce; };
struct Blow { Choice c; int dmg, heal, thorns, burned; bool crit, weak; };   // what one tree did this round

// roots = health, leaves = damage, wood = armor. A tree in bad shape fights with less health.
static bool inBalance(const Packet& p, uint8_t roots10) { int l = p.leaves5 * 2, r = min<int>(roots10, 100) * 22 / 10; return abs(l - r) * 5 <= l + r; }   // a balanced tree gets its special sooner
static Fighter fighterOf(const Packet& p, uint8_t roots10, uint32_t nonce) {
  Fighter f = {}; f.sp = p.species; f.maxhp = f.hp = max(20, (34 + min<int>(roots10, 100) * 63 / 100) * (50 + p.health / 2) / 100);
  f.dmg = 8 + min<int>(p.leaves5, 125) * 11 / 100; f.armor = min<int>(p.wood10, 120) * 4 / 100; f.left = f.hp; f.charge = inBalance(p, roots10) ? 2 : 1; f.nonce = nonce; return f;
}
static Blow hit(const Fighter& a, const Fighter& b, Choice ca, Choice cb, int round) {
  uint32_t r = a.nonce + b.nonce * 3 + round * 7919u; r ^= r >> 16; r *= 0x7feb352d; r ^= r >> 15; r *= 0x846ca68b; r ^= r >> 16;
  Blow o = {}; o.c = ca; const int late = round > 12 ? (round - 12) * 15 : 0;       // long fights get fiercer
  if (ca.move == M_BARK) { o.heal = late ? 0 : a.maxhp * (2 + ca.power / 25) / 100; return o; }
  int d = a.dmg * (60 + ca.power * 8 / 10) / 100 * (90 + r % 21) / 100; const bool sp = ca.move == M_SPECIAL;
  if (sp) { static const int K[6] = {136, 123, 178, 165, 162, 130}; d = d * K[a.sp] / 100; if (cb.move == M_LEAF) { d = d * 75 / 100; o.weak = true; } }
  if ((int)(r >> 8 & 127) < 10 + ca.power / 8) { d = d * 3 / 2; o.crit = true; }
  if (!(sp && a.sp == 3)) d -= b.armor;
  if (!sp && cb.move == M_BARK) { d = d * (60 - cb.power * 4 / 10) / 100; o.thorns = 2 + b.armor + cb.power / 20; }
  d += d * late / 100; o.dmg = max(1, d);
  if (sp && a.sp == 0) o.heal = a.maxhp * 10 / 100; if (sp && a.sp == 5) o.heal = o.dmg / 2;
  return o;
}
// One round, both at the same time. Works the same on both sticks.
static void fightRound(Fighter& a, Fighter& b, Choice ca, Choice cb, int round, Blow& oa, Blow& ob) {
  if (ca.move == M_SPECIAL && a.charge < 3) ca.move = M_LEAF; if (cb.move == M_SPECIAL && b.charge < 3) cb.move = M_LEAF;
  oa = hit(a, b, ca, cb, round); ob = hit(b, a, cb, ca, round);
  a.charge = ca.move == M_SPECIAL ? 0 : min(3, a.charge + 1); b.charge = cb.move == M_SPECIAL ? 0 : min(3, b.charge + 1);
  if (ca.move == M_SPECIAL && a.sp == 4) b.charge = 0; if (cb.move == M_SPECIAL && b.sp == 4) a.charge = 0;
  oa.burned = a.burn ? 4 : 0; ob.burned = b.burn ? 4 : 0; if (a.burn) a.burn--; if (b.burn) b.burn--;
  if (ca.move == M_SPECIAL && a.sp == 1) b.burn = 3; if (cb.move == M_SPECIAL && b.sp == 1) a.burn = 3;
  a.left = min(a.maxhp, a.hp + oa.heal - ob.dmg - oa.thorns - oa.burned); b.left = min(b.maxhp, b.hp + ob.heal - oa.dmg - ob.thorns - ob.burned);   // left can go below zero: if both fall, the one closest to zero wins
  a.hp = max(0, a.left); b.hp = max(0, b.left);
}

enum DuelState : uint8_t { D_LOBBY, D_FIGHT, D_OVER, D_GONE };
struct Duel {
  uint8_t me[6], foe[6]; bool want, bot; uint32_t nonce, foeNonce, heard; DuelState state; uint8_t round; Choice now, before;
  Packet myTree, foeTree; uint8_t myRoots; Fighter a, b; Blow oa, ob; bool fresh;   // fresh: a round was just fought

  void begin(const uint8_t* mac, const Packet& t, uint8_t roots10, uint32_t n) { memset(this, 0, sizeof(*this)); memcpy(me, mac, 6); myTree = t; myRoots = roots10; nonce = n | 1; }
  void challenge(const uint8_t* mac) { memcpy(foe, mac, 6); want = true; }
  void fight(const Packet& t, uint8_t roots10, uint32_t n, uint32_t ms) { foeTree = t; foeNonce = n; a = fighterOf(myTree, myRoots, nonce); b = fighterOf(t, roots10, n); state = D_FIGHT; round = 1; now = before = {}; heard = ms; }
  void out(DuelMsg& m) const { memset(&m, 0, sizeof(m)); m.magic = DUEL_MAGIC; memcpy(m.from, me, 6); if (want) memcpy(m.to, foe, 6); m.nonce = nonce; m.peer = foeNonce; m.fighting = state != D_LOBBY; m.round = round; m.now = now; m.before = before; m.roots10 = myRoots; m.tree = myTree; }
  static bool ok(const uint8_t* d, int len) {
    if (len != sizeof(DuelMsg)) return false; DuelMsg m; memcpy(&m, d, sizeof(m));
    return m.magic == DUEL_MAGIC && m.nonce && m.fighting < 2 && m.now.move <= 3 && m.before.move <= 3 && m.now.power <= 100 && m.before.power <= 100 && packetOk((const uint8_t*)&m.tree, sizeof(Packet)) && (m.tree.flags & F_TREE);
  }
  void in(const DuelMsg& m, uint32_t ms) {
    if (bot || !want || memcmp(m.from, foe, 6) || memcmp(m.to, me, 6)) return;
    if (state == D_LOBBY && (!m.fighting || m.peer == nonce)) fight(m.tree, m.roots10, m.nonce, ms);
    if (state == D_LOBBY || state == D_GONE || m.nonce != foeNonce) return;
    heard = ms; if (state != D_FIGHT || !now.move || !m.fighting) return;
    if (m.round == round && m.now.move) step(m.now); else if (m.round == round + 1 && m.before.move) step(m.before);   // they are one round ahead: use what they did
  }
  void choose(Choice c) { if (state == D_FIGHT && !now.move) now = c; }
  void step(Choice theirs) {
    fightRound(a, b, now, theirs, round, oa, ob); before = now; now = {}; round++; fresh = true;
    if (!a.hp || !b.hp || round > 40) state = D_OVER;
  }
  void tick(uint32_t ms, uint32_t dice) {
    if (state != D_FIGHT) return;
    if (bot) { if (now.move) { Choice c; c.power = 25 + dice % 60; int d = dice >> 8 & 127; c.move = b.charge >= 3 && d < 75 ? M_SPECIAL : a.charge >= 3 ? (d < 90 ? M_LEAF : M_BARK) : d < 82 ? M_LEAF : M_BARK; step(c); } }
    else if ((int32_t)(ms - heard) > 8000) state = D_GONE;
  }
  int result() const { int x = a.left * 1000 / a.maxhp, y = b.left * 1000 / b.maxhp; return x > y ? 1 : x < y ? -1 : 0; }
};
