// Generations Arena .shader file 
// Version: Beta .99a
// Updated: 12/01/01
// Written by: [WaRdeN]  sinwarden@planetquake.com
textures/genarena/glass
{
	qer_trans 0.40
	surfaceparm alphashadow
	surfaceparm nolightmap
	{
		map models/breakables/glassfx.jpg
		blendFunc GL_ONE GL_ONE
		tcgen environment
		rgbGen identity
	}
}

textures/genarena/ladderclip
{
	qer_trans 0.40
	surfaceparm nolightmap
	surfaceparm nomarks
	surfaceparm nodraw
	surfaceparm nonsolid
	surfaceparm playerclip
	surfaceparm noimpact
	surfaceparm ladder
}


textures/common/ladderclip
{
	qer_trans 0.40
	qer_editorimage textures/common/bluegoal.tga
	surfaceparm nolightmap
	surfaceparm nomarks
	surfaceparm nodraw
	surfaceparm nonsolid
	surfaceparm playerclip
	surfaceparm noimpact
	surfaceparm ladder
}
