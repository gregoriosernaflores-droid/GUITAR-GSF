#pragma once
// 16 semicorcheas por compás. D = abajo, U = arriba, . = silencio.
// Patrones PROPUESTOS (no transcritos del video): edítalos a tu estilo.
enum Art { BASE, APOYO, STACCATO, ARPEGGIO, NUM_ART };
struct Pattern { const char* bar[NUM_ART]; const char* fill[NUM_ART]; };
static const Pattern kPatterns[3] = {
 // Sureña
 {{"D...D.U.D...D.U.", "..D...D...D...D.", "....D.......D...", "D.D.D.D.D.D.D.D."},
  {"D...D.U.D.U.DUDU", "..D...D...D.D.DU", "....D.....D.D.D.", "D.D.D.D.DDDDDDDD"}},
 // Tradicional
 {{"D.....U.D.....U.", "....D.......D...", "..D...D...D...D.", "D...D...D...D..."},
  {"D.....U.D.U.D.U.", "....D.......D.D.", "..D...D...D.DDD.", "D...D...D.D.D.D."}},
 // Moderna
 {{"D..UD.U.D..UD.U.", "..D..D....D..D..", "D..D..D...D.D...", "DD.DD.D.DD.DD.D."},
  {"D..UD.U.DUDUDUDU", "..D..D....D.DDDD", "D..D..D.DDD.D.D.", "DD.DD.D.DDDDDDDD"}}
};
// Loop de 4 compases: el cuarto es la variación.
inline char stepAt(int pattern, int art, long step)
{
    const long bar = (step / 16) % 4;
    const Pattern& p = kPatterns[pattern];
    return (bar == 3 ? p.fill : p.bar)[art][step % 16];
}
