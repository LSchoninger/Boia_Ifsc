// =========================================================
// TAMBOR DE SENSORES SUBMERSOS (146mm) - PARAMÉTRICO
// =========================================================

// --- Resolução das curvas ---
fn_externo = 128;
fn_furos   = 64;
eps        = 0.2; // Folga matemática para evitar faces coplanares

// --- Corpo Principal ---
diametro_externo = 146;   // Folga para tubo PVC 150mm
altura_tambor    = 84;    // Altura total do tambor
espessura_parede = 4.5;   // Parede lateral externa
espessura_tampa  = 5.0;   // Espessura do teto plano (base na mesa 3D)

// --- Tubo Central (Cano 3/4") ---
furo_central_d   = 26.5;  // Diâmetro interno (cano 3/4" + folga)
parede_central   = 4.5;   // Espessura da parede do tubo central
altura_central   = 88;    // Se > altura_tambor, passa um pouco por baixo

// --- Nervuras Internas de Reforço (em cruz) ---
espessura_nervura = 4.0;
altura_nervura    = 35.0; // Altura descendo a partir da tampa interna

// --- Janelas Laterais em Losango ---
num_janelas       = 4;
tamanho_losango   = 26;   // Lado do quadrado rotacionado a 45°
angulo_janelas    = 45;   // Alinhamento das janelas (0° ou 45°)

// --- Sensores: [angulo°, distancia_centro, d_superior, d_inferior, prof_degrau, parede, altura_tubo] ---
// Ajuste os diâmetros conforme os seus sensores (pH, OD, Condutividade, Turbidez)
sensores = [
    [0,   44, 34, 22, 45, 4.5, 84], // Sensor 1 (Maior)
    [90,  44, 26, 16, 45, 4.5, 80], // Sensor 2 (Médio)
    [180, 44, 30, 18, 45, 4.5, 84], // Sensor 3 (Médio-Grande)
    [270, 44, 24, 14, 45, 4.5, 80]  // Sensor 4 (Médio)
];

// --- Furo Auxiliar Pequeno (ex: sonda de temperatura / cabo) ---
aux_ativo     = true;
aux_angulo    = 45;
aux_distancia = 56;
aux_furo_d    = 8.0;
aux_parede    = 3.0;
aux_altura    = 60;

// =========================================================
// CONSTRUÇÃO DA GEOMETRIA
// =========================================================

module corpo_principal() {
    difference() {
        // 1. UNIÃO: Casca externa + Tubo central + Nervuras + Tubos dos sensores
        union() {
            // Casca externa oca com tampa plana no topo (Z = altura_tambor)
            difference() {
                cylinder(h = altura_tambor, d = diametro_externo, $fn = fn_externo);
                translate([0, 0, -eps])
                    cylinder(
                        h = altura_tambor - espessura_tampa + eps,
                        d = diametro_externo - 2 * espessura_parede,
                        $fn = fn_externo
                    );
            }

            // Tubo central maciço (descendo a partir da tampa superior)
            translate([0, 0, altura_tambor - altura_central])
                cylinder(
                    h = altura_central,
                    d = furo_central_d + 2 * parede_central,
                    $fn = fn_furos
                );

            // 4 Nervuras internas em cruz (encostadas na tampa e fundidas nas paredes)
            for (ang = [45, 135]) {
                rotate([0, 0, ang])
                    translate([0, 0, altura_tambor - espessura_tampa - altura_nervura / 2])
                        cube([
                            diametro_externo - espessura_parede, // Entra na parede externa sem vazar
                            espessura_nervura,
                            altura_nervura
                        ], center = true);
            }

            // Paredes externas (tubos) dos 4 sensores
            for (s = sensores) {
                ang = s[0]; dist = s[1]; d_sup = s[2]; parede = s[5]; h_tubo = s[6];
                rotate([0, 0, ang])
                    translate([dist, 0, altura_tambor - h_tubo])
                        cylinder(h = h_tubo, d = d_sup + 2 * parede, $fn = fn_furos);
            }

            // Tubo do furo auxiliar pequeno
            if (aux_ativo) {
                rotate([0, 0, aux_angulo])
                    translate([aux_distancia, 0, altura_tambor - aux_altura])
                        cylinder(h = aux_altura, d = aux_furo_d + 2 * aux_parede, $fn = fn_furos);
            }
        }

        // 2. SUBTRAÇÃO: Furo central + Furos com degrau + Furo auxiliar + Losangos
        
        // Furo central vazado (vara tudo)
        translate([0, 0, altura_tambor - altura_central - eps])
            cylinder(h = altura_central + 2 * eps, d = furo_central_d, $fn = fn_furos);

        // Furos dos 4 sensores (com degrau interno)
        for (s = sensores) {
            ang = s[0]; dist = s[1]; d_sup = s[2]; d_inf = s[3]; prof = s[4]; h_tubo = s[6];
            rotate([0, 0, ang])
                translate([dist, 0, 0]) {
                    // Parte superior (mais larga)
                    translate([0, 0, altura_tambor - prof])
                        cylinder(h = prof + eps, d = d_sup, $fn = fn_furos);
                    // Parte inferior (mais estreita, varando o fundo do tubo)
                    translate([0, 0, altura_tambor - h_tubo - eps])
                        cylinder(h = h_tubo + 2 * eps, d = d_inf, $fn = fn_furos);
                }
        }

        // Furo auxiliar pequeno
        if (aux_ativo) {
            rotate([0, 0, aux_angulo])
                translate([aux_distancia, 0, altura_tambor - aux_altura - eps])
                    cylinder(h = aux_altura + 2 * eps, d = aux_furo_d, $fn = fn_furos);
        }

        // Janelas laterais em losango (45°)
        for (i = [0 : num_janelas - 1]) {
            rotate([0, 0, angulo_janelas + i * (360 / num_janelas)])
                translate([diametro_externo / 2, 0, altura_tambor / 2])
                    rotate([45, 0, 0])
                        cube([espessura_parede * 4, tamanho_losango, tamanho_losango], center = true);
        }
    }
}

// =========================================================
// RENDERIZAÇÃO FINAL
// Descomente a rotação abaixo para já exportar de cabeça para baixo (pronto para fatiar)
// =========================================================

// translate([0, 0, altura_tambor]) rotate([180, 0, 0])
corpo_principal();