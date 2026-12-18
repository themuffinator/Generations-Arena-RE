models/players/grunt/stroggslave
{
	{
		map models/players/grunt/stroggslave.tga
		blendFunc GL_ONE GL_ZERO
		rgbGen lightingDiffuse
	}
	{
		map models/players/grunt/stroggslave_g.tga
		blendFunc GL_ONE GL_ONE
		rgbGen wave triangle 1 3 1 .1
	}
}


models/players/biker/swine
{
	cull none
	{
		map models/players/biker/swine.tga
		alphaFunc GE128
		depthWrite
		rgbGen lightingDiffuse
	}
}


models/players/biker/swine_h
{
	cull none
	{
		map models/players/biker/swine_h.tga
		alphaFunc GE128
		depthWrite
		rgbGen lightingDiffuse
	}
}