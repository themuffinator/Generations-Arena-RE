// BFG Ball

Q3_BFG_Ball
{
	deformVertexes autosprite
	cull disable
	{
		clampmap models/weaphits/bfg04.tga
		blendFunc GL_ONE GL_ONE
		rgbGen wave sin 1 0 0 0
		tcMod rotate 333
	}
	{
		clampmap models/weaphits/bfg04.tga
		blendFunc GL_ONE GL_ONE
		rgbGen wave sin 1 0 0 0
		tcMod rotate -100
	}
}

// BFG Particle

Q3_BFG_Particle
{
	deformVertexes autosprite
	cull disable
	{
		clampmap models/weaphits/bfg05.tga
		blendFunc GL_ONE GL_ONE
		rgbGen vertex
		tcMod stretch sin 0.7 0.3 0 4
		tcMod rotate 720
	}
	{
		clampmap models/weaphits/bfg05.tga
		blendFunc GL_ONE GL_ONE
		rgbGen vertex
		tcMod stretch sin 0.7 0.3 0.5 4
		tcMod rotate -600
	}
}
