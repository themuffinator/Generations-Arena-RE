
testscript_1
{
	surfaceparm trans
	{
		map models/powerups/health/doom_smallhealth_vial.jpg
		blendFunc blend
		alphaGen wave sin 0.85 0.1 0 0.66
		rgbGen lightingdiffuse
		depthWrite
	}
}

models/players/doom/doom_f_clear
{
	cull none
	{
		map models/players/doom/doom_f.tga	
		blendfunc blend
		alphaGen wave sin 0.5 0 0 0
		rgbGen lightingDiffuse		
		tcGen environment
		DepthWrite
	}
	{
		map models/players/doom/doom_fx.tga
		blendfunc gl_ONE gl_ONE 		
		rgbGen lightingDiffuse
		tcGen environment
		DepthWrite
	}
}
models/players/doom/doom_helmet
{
	cull none
	{
		map models/players/doom/doom.tga
		rgbGen lightingDiffuse
	}
}

models/players/doom/phobos_f_clear
{    
	cull none
	{
		map textures/effects/tinfx.tga
		blendFunc blend
		alphaGen wave sin 0.5 0 0 0
		tcGen environment
		DepthWrite
	} 
	{
		map models/players/doom/phobos_f.tga
		blendfunc blend
		rgbGen lightingDiffuse
		tcGen environment
		DepthWrite
	}
}

models/players/doom/phobos_helmet
{
	cull none
	{
		map models/players/doom/phobos.tga
		rgbGen lightingDiffuse
	}
}

models/players/doom/red_helmet
{
	cull none
	{
		map models/players/doom/red.tga
		rgbGen lightingDiffuse
	}
}
models/players/doom/blue_helmet
{
	cull none
	{
		map models/players/doom/blue.tga
		rgbGen lightingDiffuse
	}
}

models/players/doom/veteran_helmet
{
	cull none
	{
		map models/players/doom/veteran.tga
		rgbGen lightingDiffuse
	}
}

