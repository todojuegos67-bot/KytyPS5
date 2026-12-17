// Traído de todojuegos67-bot/kytyps5 (GPL-2)
// (regalo1) The gifts for the online points (ds-regalos.inc): one every 50 points, from the tier of the player's total.
// Generated from the game's own data (PPSA01341-app0/cp11demonssouls/dvdroot): param/gameparam/gameparam.parambnd
// (EquipParamGoods / Weapon / Protector / Accessory, Magic, EquipMtrlSetParam, ShopLineupParam; paramdef/paramdef.paramdefbnd)
// and the names of msg/na_english + msg/spanish item.msgbnd. Left out always:
//  - demon souls (goods 7, 15-34, 45) and everything made with them: weapons whose EquipMtrlSet holds one (Northern
//    Regalia 21500, Blueblood Sword 21700, Morion Blade 21900, Needle of Eternal Agony 30400, Large Sword of Searching 40900,
//    Dozer Axe 50500, Meat Cleaver 60700, Insanity Catalyst 90200, Lava Bow 130500) and the spells / miracles the
//    ShopLineupParam sells for a demon soul (mtrlId 10-38: Magic 1002, 1004-1006, 1008-1011, 1014, 1016-1021, 2000-2006, 2009);
//  - keys and quest items (goods 8-14, 35-44, 99, 1033; Storm Ruler 21100), the wandering-ghost and dummy rows (x9000);
//  - online items: the eye stones 9995-9999, Stone of Ephemeral Eyes 1021, Augite of Guidance 1022, Shard of Archstone 1020;
//  - soul items (1014, 1025-1032), the hair styles, "No Equipment" and the rows without a name.
// kind: W weapon / A armour / R ring / G goods / M magic (the DemonsSoulsInventory kinds). unique: given once (never
// again, the server keeps them per account); the rest (consumables, arrows, stones) may come again.
// The name on screen comes from the game's own text (the player's language); "en" here is the fallback.
struct GiftItem {
	int         tier;
	char        kind;
	int         id, quantity;
	bool        unique;
	const char* en;
};
constexpr GiftItem kGifts[] = {
	// ---- tier 0: 0-999 pts (sin medalla): curacion y apoyo
	{0, 'G', 1000, 3, false, "Crescent Moon Grass"}, // Hierba de la luna creciente
	{0, 'G', 1001, 3, false, "Half Moon Grass"}, // Hierba de la media luna
	{0, 'G', 1002, 3, false, "Late Moon Grass"}, // Hierba de la luna decreciente
	{0, 'G', 1003, 3, false, "Full Moon Grass"}, // Hierba de la luna llena
	{0, 'G', 1004, 1, false, "New Moon Grass"}, // Hierba de la luna nueva
	{0, 'G', 1009, 1, false, "Dark Moon Grass"}, // Hierba de la luna oscura
	{0, 'G', 1005, 2, false, "Fresh Spice"}, // Especia fresca
	{0, 'G', 1006, 2, false, "Old Spice"}, // Especia vieja
	{0, 'G', 1007, 2, false, "Royal Lotus"}, // Loto real
	{0, 'G', 1008, 2, false, "Widow's Lotus"}, // Loto de la viuda
	{0, 'G', 1023, 2, false, "Soldier's Lotus"}, // Loto del soldado
	{0, 'G', 1015, 1, false, "Turpentine"}, // Trementina
	{0, 'G', 1016, 1, false, "Black Turpentine"}, // Trementina negra
	{0, 'G', 1017, 1, false, "Sticky White Stuff"}, // Materia pegajosa blanca
	{0, 'G', 1011, 5, false, "Throwing Knife"}, // Cuchillo arrojadizo
	{0, 'G', 1012, 5, false, "Kunai"}, // Kunai
	{0, 'G', 1013, 5, false, "Firebomb"}, // Bomba incendiaria
	{0, 'G', 1024, 5, false, "Secret Throwing Dagger"}, // Daga arrojadiza secreta
	{0, 'W', 160000, 20, false, "Arrow"}, // Flecha
	{0, 'W', 160100, 20, false, "Heavy Arrow"}, // Flecha pesada
	{0, 'W', 160200, 20, false, "Light Arrow"}, // Flecha ligera
	{0, 'W', 160400, 20, false, "Fire Arrow"}, // Flecha de fuego
	{0, 'W', 160500, 20, false, "Rotten Arrow"}, // Flecha pútrida
	{0, 'W', 160600, 20, false, "Holy Arrow"}, // Flecha sagrada
	{0, 'W', 160800, 20, false, "Wooden Arrow"}, // Flecha de madera
	{0, 'W', 170000, 20, false, "Bolt"}, // Perno
	{0, 'W', 170100, 20, false, "Heavy Bolt"}, // Perno pesado
	{0, 'W', 170200, 20, false, "Black Bolt"}, // Perno negro
	{0, 'W', 170300, 20, false, "Wooden Bolt"}, // Perno de madera
	{0, 'G', 2000, 2, false, "Shard of Hardstone"}, // Frag. de Piedra dura
	{0, 'G', 2004, 2, false, "Shard of Sharpstone"}, // Frag. de Piedra afilada
	// ---- tier 1: 1000-1999 (bronce): materiales de mejora comunes y medios, anillos menores, catalizadores y talismanes basicos
	{1, 'G', 2001, 1, false, "Large Hardstone Shard"}, // Frag. Piedra dura grande
	{1, 'G', 2002, 1, false, "Chunk of Hardstone"}, // Trozo de Piedra dura
	{1, 'G', 2005, 1, false, "Large Sharpstone Shard"}, // Frag. Piedra afil. grande
	{1, 'G', 2006, 1, false, "Chunk of Sharpstone"}, // Trozo de Piedra afilada
	{1, 'G', 2012, 1, false, "Shard of Clearstone"}, // Frag. de Piedra clara
	{1, 'G', 2013, 1, false, "Chunk of Clearstone"}, // Trozo de Piedra clara
	{1, 'G', 2015, 1, false, "Shard of Greystone"}, // Fragmento de Piedra gris
	{1, 'G', 2016, 1, false, "Chunk of Greystone"}, // Trozo de Piedra gris
	{1, 'G', 2021, 1, false, "Shard of Bladestone"}, // Frag. de Piedra cuchilla
	{1, 'G', 2022, 1, false, "Chunk of Bladestone"}, // Trozo de Piedra cuchilla
	{1, 'G', 2024, 1, false, "Shard of Spiderstone"}, // Fragmento de Piedra araña
	{1, 'G', 2025, 1, false, "Chunk of Spiderstone"}, // Trozo de Piedra araña
	{1, 'G', 2027, 1, false, "Shard of Mercurystone"}, // Frag. de Piedra mercurio
	{1, 'G', 2028, 1, false, "Chunk of Mercurystone"}, // Trozo de Piedra mercurio
	{1, 'G', 2030, 1, false, "Shard of Dragonstone"}, // Frag. de Piedra dragón
	{1, 'G', 2031, 1, false, "Chunk of Dragonstone"}, // Trozo de Piedra dragón
	{1, 'G', 2033, 1, false, "Shard of Suckerstone"}, // Frag. Piedra sanguijuela
	{1, 'G', 2034, 1, false, "Chunk of Suckerstone"}, // Trozo de Piedra sanguijuela
	{1, 'G', 2036, 1, false, "Shard of Marrowstone"}, // Frag. de Piedra médula
	{1, 'G', 2037, 1, false, "Chunk of Marrowstone"}, // Trozo de Piedra médula
	{1, 'G', 2039, 1, false, "Shard of Moonlightstone"}, // Frag. de Piedra luz lunar
	{1, 'G', 2040, 1, false, "Chunk of Moonlightstone"}, // Trozo de Piedra luz lunar
	{1, 'G', 2042, 1, false, "Shard of Darkmoonstone"}, // Frag. Piedra sombra luna
	{1, 'G', 2043, 1, false, "Chunk of Darkmoonstone"}, // Trozo Piedra sombra luna
	{1, 'G', 2045, 1, false, "Shard of Faintstone"}, // Frag. de Piedra débil
	{1, 'G', 2046, 1, false, "Chunk of Faintstone"}, // Trozo de Piedra débil
	{1, 'G', 2048, 1, false, "Shard of Cloudstone"}, // Fragmento de Piedra nube
	{1, 'G', 2049, 1, false, "Chunk of Cloudstone"}, // Trozo de Piedra nube
	{1, 'G', 2055, 1, false, "Large Clearstone Shard"}, // Gran fragmento de Piedra clara
	{1, 'G', 2056, 1, false, "Large Greystone Shard"}, // Gran fragmento de Piedra gris
	{1, 'G', 2057, 1, false, "Large Bladestone Shard"}, // Gran frag. de Piedra cuchilla
	{1, 'R', 102, 1, true, "Clever Rat's Ring"}, // Anillo de la rata lista
	{1, 'R', 103, 1, true, "Dull Rat's Ring"}, // Anillo de la rata torpe
	{1, 'R', 105, 1, true, "Fragrant Ring"}, // Anillo fragante
	{1, 'R', 107, 1, true, "Ring of Flame Resistance"}, // Anillo resistencia al fuego
	{1, 'R', 108, 1, true, "Ring of Poison Resistance"}, // Anillo resistencia al veneno
	{1, 'R', 109, 1, true, "Ring of Magical Sharpness"}, // Anillo de agudeza mágica
	{1, 'R', 110, 1, true, "Ring of Magical Dullness"}, // Anillo de torpeza mágica
	{1, 'R', 111, 1, true, "Ring of Magical Nature"}, // Anillo de naturaleza mágica
	{1, 'R', 112, 1, true, "Ring of Sincere Prayer"}, // Anillo de oración sincera
	{1, 'R', 113, 1, true, "Cling Ring"}, // Anillo de adhesión
	{1, 'R', 116, 1, true, "Thief's Ring"}, // Anillo del ladrón
	{1, 'R', 117, 1, true, "Graverobber's Ring"}, // Anillo del ladrón de tumbas
	{1, 'R', 125, 1, true, "Ring of Gash Resistance"}, // Anillo resistencia a los cortes
	{1, 'R', 126, 1, true, "Ring of Disease Resistance"}, // Anillo resistencia a la peste
	{1, 'W', 90000, 1, true, "Wooden Catalyst"}, // Catalizador de madera
	{1, 'W', 90400, 1, true, "Talisman of God"}, // Talismán de Dios
	{1, 'W', 90500, 1, true, "Talisman of Beasts"}, // Talismán de bestias
	// ---- tier 2: 2000-2999 (plata): armas, armaduras y escudos normales
	{2, 'W', 10000, 1, true, "Dagger"}, // Daga
	{2, 'W', 10100, 1, true, "Parrying Dagger"}, // Daga de paradas
	{2, 'W', 10200, 1, true, "Mail Breaker"}, // Rompemalla
	{2, 'W', 10700, 1, true, "Secret Dagger"}, // Daga secreta
	{2, 'W', 20000, 1, true, "Short Sword"}, // Espada corta
	{2, 'W', 20100, 1, true, "Broadsword"}, // Espada ancha
	{2, 'W', 20200, 1, true, "Long Sword"}, // Espada larga
	{2, 'W', 20300, 1, true, "Flamberge"}, // Flamígera
	{2, 'W', 20400, 1, true, "Bastard Sword"}, // Espada bastarda
	{2, 'W', 20500, 1, true, "Claymore"}, // Claymore
	{2, 'W', 20600, 1, true, "Great Sword"}, // Espada de dos manos
	{2, 'W', 21300, 1, true, "Knight Sword"}, // Espada de caballero
	{2, 'W', 30000, 1, true, "Rapier"}, // Estoque
	{2, 'W', 30100, 1, true, "Estoc"}, // Ropera
	{2, 'W', 30300, 1, true, "Spiral Rapier"}, // Estoque espiral
	{2, 'W', 40000, 1, true, "Scimitar"}, // Cimitarra
	{2, 'W', 40100, 1, true, "Kilij"}, // Kilij
	{2, 'W', 40200, 1, true, "Shotel"}, // Shotel
	{2, 'W', 40300, 1, true, "Falchion"}, // Bracamarte
	{2, 'W', 40400, 1, true, "Uchigatana"}, // Uchigatana
	{2, 'W', 50000, 1, true, "Battle Axe"}, // Hacha de guerra
	{2, 'W', 50200, 1, true, "Great Axe"}, // Gran hacha
	{2, 'W', 50300, 1, true, "Crescent Axe"}, // Hacha de la luna creciente
	{2, 'W', 50400, 1, true, "Guillotine Axe"}, // Hacha guillotina
	{2, 'W', 60000, 1, true, "Club"}, // Garrote
	{2, 'W', 60100, 1, true, "Mace"}, // Maza
	{2, 'W', 60200, 1, true, "War Pick"}, // Pico de guerra
	{2, 'W', 60300, 1, true, "Morning Star"}, // Estrella de la mañana
	{2, 'W', 60600, 1, true, "Pickaxe"}, // Zapapico
	{2, 'W', 70000, 1, true, "Short Spear"}, // Lanza corta
	{2, 'W', 70100, 1, true, "Winged Spear"}, // Lanza alada
	{2, 'W', 80000, 1, true, "War Scythe"}, // Guadaña de guerra
	{2, 'W', 80100, 1, true, "Mirdan Hammer"}, // Martillo Mirdan
	{2, 'W', 80200, 1, true, "Halberd"}, // Alabarda
	{2, 'W', 100000, 1, true, "Iron Knuckles"}, // Cestus
	{2, 'W', 100100, 1, true, "Claws"}, // Garras
	{2, 'W', 130000, 1, true, "Short Bow"}, // Arco corto
	{2, 'W', 130100, 1, true, "Compound Short Bow"}, // Arco corto compuesto
	{2, 'W', 130200, 1, true, "Long Bow"}, // Arco largo
	{2, 'W', 130300, 1, true, "Compound Long Bow"}, // Arco largo compuesto
	{2, 'W', 140000, 1, true, "Light Crossbow"}, // Ballesta ligera
	{2, 'W', 140100, 1, true, "Heavy Crossbow"}, // Ballesta pesada
	{2, 'W', 140200, 1, true, "Gargoyle Crossbow"}, // Ballesta gárgola
	{2, 'W', 150000, 1, true, "Buckler"}, // Rodela
	{2, 'W', 150100, 1, true, "Wooden Shield"}, // Escudo de madera
	{2, 'W', 150200, 1, true, "Kite Shield"}, // Escudo cometa
	{2, 'W', 150300, 1, true, "Heater Shield"}, // Escudo heraldo
	{2, 'W', 150500, 1, true, "Spiked Shield"}, // Escudo con púas
	{2, 'W', 150800, 1, true, "Soldier's Shield"}, // Escudo del soldado
	{2, 'W', 150900, 1, true, "Knight's Shield"}, // Escudo del caballero
	{2, 'W', 151000, 1, true, "Slave's Shield"}, // Escudo del esclavo
	{2, 'W', 151300, 1, true, "Steel Shield"}, // Escudo de acero
	{2, 'W', 151400, 1, true, "Purple Flame Shield"}, // Escudo de llama púrpura
	{2, 'W', 151500, 1, true, "Leather Shield"}, // Escudo de cuero
	{2, 'A', 100300, 1, true, "Leather Cap"}, // Gorra de cuero
	{2, 'A', 100400, 1, true, "Chain Helmet"}, // Casco de malla
	{2, 'A', 100500, 1, true, "Mirdan Helmet"}, // Casco Mirdan
	{2, 'A', 100600, 1, true, "Plate Helmet"}, // Casco metálico
	{2, 'A', 100800, 1, true, "Brushwood Helmet"}, // Casco sotobosque
	{2, 'A', 200300, 1, true, "Leather Armor"}, // Armadura de cuero
	{2, 'A', 200400, 1, true, "Chain Mail"}, // Cota de malla
	{2, 'A', 200500, 1, true, "Mirdan Scale Mail"}, // Cota de escamas Mirdan
	{2, 'A', 200600, 1, true, "Coat of Plate"}, // Cota de plata
	{2, 'A', 200800, 1, true, "Brushwood Armor"}, // Armadura sotobosque
	{2, 'A', 300300, 1, true, "Leather Gloves"}, // Guantes de cuero
	{2, 'A', 300400, 1, true, "Chain Gloves"}, // Guantes de malla
	{2, 'A', 300500, 1, true, "Mirdan Gauntlets"}, // Guanteletes Mirdan
	{2, 'A', 300600, 1, true, "Plate Gauntlets"}, // Guanteletes de plata
	{2, 'A', 300800, 1, true, "Brushwood Gauntlets"}, // Guanteletes sotobosque
	{2, 'A', 400300, 1, true, "Leather Boots"}, // Botas de cuero
	{2, 'A', 400400, 1, true, "Hard Leather Boots"}, // Botas de cuero rígido
	{2, 'A', 400500, 1, true, "Mirdan Leggings"}, // Polainas Mirdan
	{2, 'A', 400600, 1, true, "Plate Leggings"}, // Polainas de plata
	{2, 'A', 400800, 1, true, "Brushwood Leggings"}, // Polainas sotobosque
	// ---- tier 3: 3000-3999 (oro): armas y armaduras raras, hechizos y milagros (sin almas de demonio), anillos raros
	{3, 'W', 10400, 1, true, "Baby's Nail"}, // Daga infantil
	{3, 'W', 10500, 1, true, "Geri's Stiletto"}, // Estilete de Geri
	{3, 'W', 10600, 1, true, "Kris Blade"}, // Kris
	{3, 'W', 20800, 1, true, "Rune Sword"}, // Espada rúnica
	{3, 'W', 20900, 1, true, "Soulbrandt"}, // Espada del Alma
	{3, 'W', 21000, 1, true, "Demonbrandt"}, // Espada del Demonio
	{3, 'W', 21400, 1, true, "Broken Sword"}, // Espada rota
	{3, 'W', 21800, 1, true, "Penetrating Sword"}, // Espada empaladora
	{3, 'W', 30200, 1, true, "Epee Rapier"}, // Estoque guardamanos
	{3, 'W', 40600, 1, true, "Blind"}, // Ciega
	{3, 'W', 60400, 1, true, "Great Club"}, // Gran garrote
	{3, 'W', 70300, 1, true, "Istarelle"}, // Istarelle
	{3, 'W', 70400, 1, true, "Scraping Spear"}, // Lanza raspadora
	{3, 'W', 80300, 1, true, "Phosphorescent Pole"}, // Arma de asta fosforescente
	{3, 'W', 90100, 1, true, "Silver Catalyst"}, // Catalizador de plata
	{3, 'W', 100200, 1, true, "Hands of God"}, // Manos de Dios
	{3, 'W', 130400, 1, true, "White Bow"}, // Arco blanco
	{3, 'W', 150400, 1, true, "Adjudicator's Shield"}, // Escudo de Adjudicador
	{3, 'W', 150600, 1, true, "Tower Shield"}, // Escudo Torre
	{3, 'W', 150700, 1, true, "Dark Silver Shield"}, // Escudo de plata oscura
	{3, 'W', 151100, 1, true, "Rune Shield"}, // Escudo rúnico
	{3, 'W', 151200, 1, true, "Large Brushwood Shield"}, // Escudo grande sotobosque
	{3, 'A', 100000, 1, true, "Gold Mask"}, // Máscara de oro
	{3, 'A', 100100, 1, true, "Silver Coronet"}, // Diadema de plata
	{3, 'A', 100200, 1, true, "Assassin's Mask"}, // Máscara del asesino
	{3, 'A', 100700, 1, true, "Fluted Helmet"}, // Casco estriado
	{3, 'A', 100900, 1, true, "Dark Silver Helmet"}, // Casco de plata oscura
	{3, 'A', 101000, 1, true, "Gloom Helmet"}, // Casco de pesar
	{3, 'A', 101400, 1, true, "Venerable Sage's Hood"}, // Capucha del sabio venerable
	{3, 'A', 101800, 1, true, "Official's Cap"}, // Gorra oficial
	{3, 'A', 101900, 1, true, "Dull Gold Helmet"}, // Casco de oro mate
	{3, 'A', 102000, 1, true, "Binded Hood"}, // Capucha vinculada
	{3, 'A', 102100, 1, true, "Three-Cornered Hat"}, // Sombrero de tres picos
	{3, 'A', 180000, 1, true, "Monk's Head Wrappings"}, // Protección de cabeza del monje
	{3, 'A', 200000, 1, true, "Shaman's Clothes"}, // Atuendo de chamán
	{3, 'A', 200100, 1, true, "Wizard's Clothes"}, // Atuendo de mago
	{3, 'A', 200200, 1, true, "Black Leather"}, // Cuero negro
	{3, 'A', 200700, 1, true, "Fluted Armor"}, // Armadura estriada
	{3, 'A', 200900, 1, true, "Dark Silver Armor"}, // Armadura de plata negra
	{3, 'A', 201000, 1, true, "Gloom Armor"}, // Armadura de pesar
	{3, 'A', 201200, 1, true, "Saint's Robe"}, // Túnica del santo
	{3, 'A', 201400, 1, true, "Venerable Sage's Robe"}, // Túnica del sabio venerable
	{3, 'A', 201800, 1, true, "Rogue's Clothes"}, // Atuendo del pícaro
	{3, 'A', 201900, 1, true, "Dull Gold Armor"}, // Armadura de oro mate
	{3, 'A', 202000, 1, true, "Binded Cross"}, // Cruz vinculada
	{3, 'A', 202100, 1, true, "Old Ragged Robes"}, // Túnica raída
	{3, 'A', 300000, 1, true, "Shaman's Armbands"}, // Brazaletes del chamán
	{3, 'A', 300100, 1, true, "Wizard's Gloves"}, // Guantes del mago
	{3, 'A', 300200, 1, true, "Black Gloves"}, // Guantes negros
	{3, 'A', 300700, 1, true, "Fluted Gauntlets"}, // Guanteletes estriados
	{3, 'A', 300900, 1, true, "Dark Silver Gauntlets"}, // Guanteletes de plata oscura
	{3, 'A', 301000, 1, true, "Gloom Gauntlets"}, // Guanteletes de pesar
	{3, 'A', 301200, 1, true, "Saint's Gloves"}, // Guantes del santo
	{3, 'A', 301400, 1, true, "Venerable Sage's Gloves"}, // Guantes del sabio venerable
	{3, 'A', 301700, 1, true, "Silver Bracelets"}, // Brazaletes de plata
	{3, 'A', 301800, 1, true, "Rogue's Gloves"}, // Guantes del pícaro
	{3, 'A', 301900, 1, true, "Dull Gold Gauntlets"}, // Guanteletes de oro mate
	{3, 'A', 302000, 1, true, "Binded Gloves"}, // Guantes vinculados
	{3, 'A', 302100, 1, true, "Old Ragged Gloves"}, // Guantes raídos
	{3, 'A', 400000, 1, true, "Shaman's Tabi"}, // Tabi del chamán
	{3, 'A', 400100, 1, true, "Wizard's Shoes"}, // Zapatos del mago
	{3, 'A', 400200, 1, true, "Black Boots"}, // Botas negras
	{3, 'A', 400700, 1, true, "Fluted Leggings"}, // Polainas estriadas
	{3, 'A', 400900, 1, true, "Dark Silver Leggings"}, // Polainas de plata oscura
	{3, 'A', 401000, 1, true, "Gloom Leggings"}, // Polainas de pesar
	{3, 'A', 401200, 1, true, "Saint's Boots"}, // Botas del santo
	{3, 'A', 401400, 1, true, "Venerable Sage's Boots"}, // Botas del sabio venerable
	{3, 'A', 401800, 1, true, "Rogue's Boots"}, // Botas del pícaro
	{3, 'A', 401900, 1, true, "Dull Gold Leggings"}, // Polainas de oro mate
	{3, 'A', 402000, 1, true, "Binded Boots"}, // Botas vinculadas
	{3, 'A', 402100, 1, true, "Old Ragged Boots"}, // Botas raídas
	{3, 'M', 1000, 1, true, "Soul Arrow"}, // Flecha de Alma
	{3, 'M', 1001, 1, true, "Flame Toss"}, // Llamarada
	{3, 'M', 1003, 1, true, "Enchant Weapon"}, // Encantar arma
	{3, 'M', 1007, 1, true, "Demon's Prank"}, // Broma demoníaca
	{3, 'M', 1012, 1, true, "Cloak"}, // Capa
	{3, 'M', 1013, 1, true, "Protection"}, // Protección
	{3, 'M', 1015, 1, true, "Water Veil"}, // Velo de agua
	{3, 'M', 2007, 1, true, "Hidden Soul"}, // Alma escondida
	{3, 'M', 2008, 1, true, "Evacuate"}, // Evacuación
	{3, 'M', 2010, 1, true, "Heal"}, // Curación
	{3, 'M', 2011, 1, true, "Antidote"}, // Antídoto
	{3, 'R', 100, 1, true, "Ring of Great Strength"}, // Anillo de gran fuerza
	{3, 'R', 104, 1, true, "Eternal Warrior's Ring"}, // Anillo del guerrero eterno
	{3, 'R', 106, 1, true, "Regenerator's Ring"}, // Anillo de regeneración
	{3, 'R', 114, 1, true, "Friend's Ring"}, // Anillo del amigo
	{3, 'R', 115, 1, true, "Foe's Ring"}, // Anillo del enemigo
	{3, 'R', 118, 1, true, "Cat's Ring"}, // Anillo del gato
	{3, 'R', 121, 1, true, "Ronin's Ring"}, // Anillo del ronin
	{3, 'R', 124, 1, true, "Ring of Devout Prayer"}, // Anillo de la oración devota
	// ---- tier 4: 4000+ (honor): piedras puras, armas raras unicas, set del Rey Antiguo, anillos unicos
	{4, 'G', 2003, 1, false, "Pure Hardstone"}, // Piedra dura pura
	{4, 'G', 2007, 1, false, "Pure Sharpstone"}, // Piedra afilada pura
	{4, 'G', 2014, 1, false, "Pure Clearstone"}, // Piedra clara pura
	{4, 'G', 2017, 1, false, "Pure Greystone"}, // Piedra gris pura
	{4, 'G', 2023, 1, false, "Pure Bladestone"}, // Piedra cuchilla pura
	{4, 'G', 2026, 1, false, "Pure Spiderstone"}, // Piedra araña pura
	{4, 'G', 2029, 1, false, "Pure Mercurystone"}, // Piedra mercurio pura
	{4, 'G', 2032, 1, false, "Pure Dragonstone"}, // Piedra dragón pura
	{4, 'G', 2035, 1, false, "Pure Suckerstone"}, // Piedra sanguijuela pura
	{4, 'G', 2038, 1, false, "Pure Marrowstone"}, // Piedra médula pura
	{4, 'G', 2041, 1, false, "Pure Moonlightstone"}, // Piedra luz lunar pura
	{4, 'G', 2044, 1, false, "Pure Darkmoonstone"}, // Piedra sombra lunar pura
	{4, 'G', 2047, 1, false, "Pure Faintstone"}, // Piedra débil pura
	{4, 'G', 2050, 1, false, "Pure Cloudstone"}, // Piedra nube pura
	{4, 'W', 20700, 1, true, "Dragon Bone Smasher"}, // Rompehuesos de dragón
	{4, 'W', 21600, 1, true, "Large Sword of Moonlight"}, // Espada grande de luz de luna
	{4, 'W', 40500, 1, true, "Hiltless"}, // Sin empuñadura
	{4, 'W', 40700, 1, true, "Magic Sword \"Makoto\""}, // Espada mágica "Makoto"
	{4, 'W', 60500, 1, true, "Bramd"}, // Bramd
	{4, 'A', 101100, 1, true, "Ancient King's Mask"}, // Máscara del rey antiguo
	{4, 'A', 201100, 1, true, "Ancient King's Breastplate"}, // Peto de bronce del rey antiguo
	{4, 'A', 301100, 1, true, "Ancient King's Gauntlets"}, // Guanteletes del rey antiguo
	{4, 'A', 401100, 1, true, "Ancient King's Leggings"}, // Polainas del rey antiguo
	{4, 'R', 101, 1, true, "Ring of Herculean Strength"}, // Anillo de fuerza hercúlea
	{4, 'R', 120, 1, true, "Ring of Avarice"}, // Anillo de avaricia
	{4, 'R', 123, 1, true, "Master's Ring"}, // Anillo del maestro
};

// (regalo3) The bosses' gifts: the ONLY way to the good tiers (2-4). The points (each 50) give tier 0 only (common items:
// cures, consumables, arrows, stones). One gift per account and boss flag (the server's regalos.json "jefes"). Flags: the
// bosses' defeated flags (ds-nivel.inc kBossFlags / ds-bossrush.inc kBosses); name: the I18n key (the player's language).
// tier by the fight's real difficulty; ADJUST HERE: 2 = normal zone boss (arms, shields, armour), 3 = strong (rare arms
// and armour, spells, miracles, rare rings), 4 = the hardest / end of each world (unique rings, rare unique weapons,
// the Old King's set, pure stones). No unique left in the tier: the tier below, then a consumable.
struct BossGift {
	uint32_t    flag;
	int         tier;
	const char* name;
};
constexpr BossGift kBossGifts[] = {
	{4096, 2, "Falange"},               // 1-1 Phalanx: normal
	{4224, 3, "Caballero de la Torre"}, // 1-2 Tower Knight: strong
	{4360, 3, "Penetrador"},            // 1-3 Penetrator: strong
	{4480, 4, "Falso Rey"},             // 1-4 False King Allant: end of world 1
	{6174, 2, "Araña Acorazada"},       // 2-1 Armor Spider: normal
	{6272, 4, "Acechador de Fuego"},    // 2-2 Flamelurker: among the hardest
	{6400, 4, "Dios Dragón"},           // 2-3 Dragon God: end of world 2
	{5123, 2, "Ídolo Necio"},           // 3-1 Fool's Idol: normal
	{5251, 4, "Devorahombres"},         // 3-2 Maneater: among the hardest
	{5380, 4, "Viejo Monje"},           // 3-3 Old Monk: end of world 3
	{4756, 2, "Juez"},                  // 4-1 Adjudicator: normal
	{4895, 4, "Viejo Héroe"},           // 4-2 Old Hero
	{4992, 4, "Rey de las Tormentas"},  // 4-3 Storm King: end of world 4
	{5650, 2, "Monstruo Sanguijuela"},  // 5-1 Leechmonger: normal
	{5770, 4, "Coloso Sucio"},          // 5-2 Dirty Colossus
	{5889, 4, "Doncella Astraea"},      // 5-3 Maiden Astraea: end of world 5
	{16952, 4, "Rey Allant"},           // Old King Allant: the last boss
};
