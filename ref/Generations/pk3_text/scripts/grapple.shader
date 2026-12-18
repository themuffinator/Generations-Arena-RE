
grappleCable
{
	sort nearest
	cull none
	{
		map models/weapons2/grapple/c_grapple.tga
                alphaFunc GE128
		depthWrite
		rgbGen lightingDiffuse
	}
}
models/weapons2/grapple/f_grapple
{
	cull disable
	sort additive
	{
		map models/weapons2/grapple/f_grapple.tga
		blendfunc GL_ONE GL_ONE
	}
}

models/objects/hooktex
{
	{
		map models/weapons2/grapple/hooktex.jpg
	}
}
