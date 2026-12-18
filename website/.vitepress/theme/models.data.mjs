// The list of models as it stands when the site is built, so that the showcase is part of the
// page before the browser fetches the current list, and remains if that fetch fails.

import { fetchModels } from './spaces.mjs'

export default {
  async load() {
    try {
      return await fetchModels()
    } catch (error) {
      // An outage of Hugging Face must not stop the site from deploying
      console.warn(`Could not list the models of the showcase: ${error.message}`)
      return []
    }
  },
}
