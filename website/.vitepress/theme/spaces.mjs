// The models that HARP's Home tab lists from Hugging Face, for the showcase on the home page.
//
// Used both when the site is built and in the browser of a visitor. The query and the filter
// mirror fetchHubListing, parseHubListing, and isReportedBroken in src/utils/ModelCatalog.h, so
// change them together.

const listingURL =
  'https://huggingface.co/api/spaces?author=teamup-tech&limit=1000' +
  '&expand[]=cardData&expand[]=runtime&expand[]=private&expand[]=disabled'

const maxPages = 20

function isReportedBroken(stage) {
  return stage.includes('ERROR') || ['PAUSED', 'STOPPED', 'NO_APP_FILE', 'DELETING'].includes(stage)
}

export function parseSpaces(spaces) {
  return spaces
    .filter((space) => space.id && !space.private && !space.disabled)
    .filter((space) => !isReportedBroken((space.runtime?.stage ?? '').toUpperCase()))
    .map(({ id, cardData }) => ({
      id,
      name: cardData?.title?.trim() || id.split('/').pop().replace(/[-_]/g, ' ').trim(),
      description: cardData?.short_description?.trim() ?? '',
      emoji: cardData?.emoji ?? '',
    }))
    .sort((a, b) => a.name.localeCompare(b.name, 'en', { numeric: true, sensitivity: 'base' }))
}

export async function fetchModels() {
  const spaces = []
  let url = listingURL

  for (let page = 0; page < maxPages && url; ++page) {
    const response = await fetch(url, { signal: AbortSignal.timeout(15000) })

    if (!response.ok) throw new Error(`status code ${response.status}`)

    spaces.push(...(await response.json()))
    url = response.headers.get('link')?.match(/<([^>]*)>\s*;\s*rel="next"/)?.[1]
  }

  return parseSpaces(spaces)
}
