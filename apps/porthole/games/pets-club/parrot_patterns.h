// The lines the parrot makes up once it is a Chatterbox: an English sentence with a word this kid has learned in each
// slot, "The {A} took my {F}. I saw it!". The slot takes the Ukrainian word as WORDS has it (or, on a tap, the English
// one, with "an" before a vowel). A slot's letter is the kind of word it takes (parrot.h's slotTakes()): A an animal, F food,
// C clothes, B the body, O outside, T a thing or the room, G a thing that goes. Colours, numbers and dog commands
// never go in: they would need Ukrainian endings.
//
// A pattern's place, from 1, is kept in the parrot's save (Made), so the list is append-only.
#pragma once
#include <stdint.h>

namespace parrot {
inline constexpr const char* PATTERNS[] = {
  "The {A} wants my {C}!",
  "The {A} sleeps in my {C}!",
  "The {A} ate my {C}!",
  "I put my {C} on the {A}!",
  "Can the {A} wear my {C}?",
  "Will my {C} fit the {A}?",
  "Nice {C}, {A}!",
  "Look! The {A} has my {T}!",
  "Help! A {A} is in my {T}!",
  "Why is the {A} on my {T}?",
  "The {A} loves my {T}!",
  "The {A} sings to my {T}!",
  "I lost my {T}. Ask the {A}!",
  "Is that my {T}, {A}?",
  "Is the {A} under my {T}?",
  "The {A} hid my {T}!",
  "The {A} gave me a {T}. Why?",
  "The {A} took my {F}. I saw it!",
  "My {F}! Not yours, {A}!",
  "Want my {F}, {A}? No way!",
  "There is a {A} in my {F}!",
  "No, {A}! That is my {F}!",
  "The {A} drives the {G}!",
  "The {A} can fly a {G}!",
  "I see a {A} on the {G}!",
  "The {A} lives in my {G}!",
  "The {A} parked my {G}!",
  "Who gave the {A} a {G}?",
  "The {A} stole the {O}!",
  "The {A} sang to the {O}!",
  "The {A} jumped over the {O}!",
  "The {A} ate the {O}!",
  "Dance with me, {A}!",
  "I am not a {A}! I am a parrot!",
  "Yesterday I was a {A}!",
  "The {A} tickled my tail!",
  "The {A} told me a joke. Ha ha!",
  "Is the {A} on my swing again?",
  "Who put the {F} on my {B}?",
  "My {B} smells like your {F}!",
  "Put the {C} on your {B}!",
  "My {B} wants to dance!",
  "Is this your {B}?",
  "Shh! The {T} is asleep!",
  "My {T} wants your {F}!",
  "The {T} likes my {C}!",
  "My {T} loves the {F}!",
  "Quick! Hide my {F}!",
  "I put the {O} in my {T}!",
  "Good night, {T}!",
  "My {F} ran away!",
  "I love you, {F}!",
  "Don't sit on the {F}!",
  "The {G} goes to the {O}!",
  "The {G} needs a {T}!",
  "There is a {G} in my {T}!",
  "Buy me a {G}! A pink one!",
  "I am faster than a {G}!",
  "The {O} is my best friend!",
  "The {O} ate my {F}!",
};
constexpr int NUM_PATTERNS = (int)(sizeof PATTERNS / sizeof PATTERNS[0]);
static_assert(NUM_PATTERNS <= 64, "makeLine() has a bit per pattern said");
}  // namespace parrot
