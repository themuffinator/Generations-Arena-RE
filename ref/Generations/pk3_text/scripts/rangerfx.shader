models/players/ranger/ranger
{
//sort additive
	{
	map models/players/ranger/ranger.tga
	      rgbGen lightingDiffuse
	}  
	{
	map models/players/ranger/qwcolorfx.tga
       //         alphaFunc GE128
	blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		depthWrite
		rgbGen entity
		alphaGen entity
	//rgbGen lightingdiffuse
	//alphaFunc GT128
	}
}
