# fixit.spec - given. The blue icon, drawn 64 by 64 from the atlas with linear filtering. The icon's four columns are
# four blues, rgb(30, 70, 190) on the left to rgb(90, 160, 250) on the right; each edge keeps its own column's blue.
lesson L27 The blue icon has an orange edge
render size 64 64 time 0.0 geometry quad texture atlas.png filter linear nomips

pixel 32 32 rgb 61 116 226 tol 2
title The middle of the icon blends its two middle columns
why Halfway across, the icon is a blend of its second and third blues, a little more of the third.

pixel 63 32 rgb 90 160 250 tol 2
title Its right edge is the lightest blue
why The last column of pixels is inside the icon's last column of texels, rgb(90, 160, 250). Orange there is the neighbouring icon's colour; a blend of the last two blues means the coordinate was kept too far in.

pixel 0 32 rgb 30 70 190 tol 2
title Its left edge is the darkest blue
why The first column of pixels is inside the icon's first column of texels, rgb(30, 70, 190).

pixel 63 63 rgb 90 160 250 tol 2
title The corner is the icon's too
why The bottom-right corner is the last column's blue as well.

requires OpImageSampleImplicitLod
title The icon is still sampled, and filtered
why The icon must scale smoothly, as the colleague wanted: texture() with the atlas's linear filtering, not texelFetch.
hint Keep texture(); change only the coordinate it is given.

forbids OpImageFetch
title No texel read by number
why texelFetch would read one texel with no filtering, which is not the icon scaling smoothly any more.
